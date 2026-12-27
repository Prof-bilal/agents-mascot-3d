#include "ManifestLoader.h"

#include "IconTextureProvider.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>

#include <csignal>
#include <unistd.h>

namespace {

QStringList jsonToStringList(const QJsonArray &arr) {
    QStringList out;
    out.reserve(arr.size());
    for (const QJsonValue &v : arr) {
        if (v.isString()) {
            out.append(v.toString());
        }
    }
    return out;
}

QString extractBetweenSentinels(const QByteArray &raw) {
    const QByteArray startTag("__OM_PATH_START__");
    const QByteArray endTag("__OM_PATH_END__");
    const int s = raw.indexOf(startTag);
    const int e = raw.indexOf(endTag, s + startTag.size());
    if (s < 0 || e < 0) {
        return {};
    }
    return QString::fromUtf8(raw.mid(s + startTag.size(), e - s - startTag.size())).trimmed();
}

QStringList fallbackShimDirs() {
    const QString home = QDir::homePath();
    return {
        home + QStringLiteral("/.local/share/mise/command-wrappers/bin"),
        home + QStringLiteral("/.local/share/mise/shims"),
        home + QStringLiteral("/.local/bin"),
        home + QStringLiteral("/.cargo/bin"),
        home + QStringLiteral("/.npm-global/bin"),
        home + QStringLiteral("/.bun/bin"),
    };
}

} // namespace

QString ManifestLoader::resolveLoginShellPath(int timeoutMs) {
    const QString inherited = qEnvironmentVariable("PATH");
    QString shell = qEnvironmentVariable("SHELL");
    if (shell.isEmpty()) {
        shell = QStringLiteral("/bin/sh");
    }

    QStringList args;
    const QString base = QFileInfo(shell).fileName();
    if (base == QLatin1String("fish")) {
        args = {QStringLiteral("-lc"),
                QStringLiteral("printf '__OM_PATH_START__%s__OM_PATH_END__' (string join : $PATH)")};
    } else if (base == QLatin1String("nu")) {
        args = {QStringLiteral("-lc"),
                QStringLiteral("print ('__OM_PATH_START__' + ($env.PATH | str join ':') + '__OM_PATH_END__')")};
    } else {
        args = {QStringLiteral("-lc"),
                QStringLiteral("printf '__OM_PATH_START__%s__OM_PATH_END__' \"$PATH\"")};
    }

    QProcess proc;
    proc.setChildProcessModifier([]() { ::setsid(); });
    proc.start(shell, args);
    QString resolved;
    if (proc.waitForStarted(500)) {
        proc.closeWriteChannel();
        if (proc.waitForFinished(timeoutMs)) {
            resolved = extractBetweenSentinels(proc.readAllStandardOutput());
        } else {
            const qint64 pid = proc.processId();
            if (pid > 0) {
                ::kill(-static_cast<pid_t>(pid), SIGKILL);
            }
            proc.waitForFinished(250);
        }
    }

    QStringList parts;
    if (!resolved.isEmpty()) {
        parts.append(resolved.split(QLatin1Char(':'), Qt::SkipEmptyParts));
    }
    if (!inherited.isEmpty()) {
        parts.append(inherited.split(QLatin1Char(':'), Qt::SkipEmptyParts));
    }
    for (const QString &shim : fallbackShimDirs()) {
        if (QDir(shim).exists() && !parts.contains(shim)) {
            parts.append(shim);
        }
    }
    parts.removeDuplicates();
    return parts.join(QLatin1Char(':'));
}

QString ManifestLoader::findBinaryInPath(const QString &binary, const QString &pathEnv) {
    if (binary.isEmpty()) {
        return {};
    }
    if (QDir::isAbsolutePath(binary)) {
        const QFileInfo fi(binary);
        return (fi.exists() && fi.isExecutable()) ? fi.absoluteFilePath() : QString();
    }
    const QStringList dirs = pathEnv.split(QLatin1Char(':'), Qt::SkipEmptyParts);
    for (const QString &dir : dirs) {
        const QFileInfo fi(dir + QLatin1Char('/') + binary);
        if (fi.exists() && fi.isFile() && fi.isExecutable()) {
            return fi.absoluteFilePath();
        }
    }
    return {};
}

QString ManifestLoader::defaultBundledManifestPath() {
    const QString sourcePath =
        QStringLiteral(OMARCHY_MASCOT_SOURCE_DATA_DIR "/agents.json");
    if (QFileInfo::exists(sourcePath)) {
        return sourcePath;
    }
    return QStringLiteral(OMARCHY_MASCOT_DATA_DIR "/agents.json");
}

QString ManifestLoader::userOverrideManifestPath() {
    const QString configHome =
        QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return configHome + QStringLiteral("/omarchy-mascot/agents.json");
}

bool ManifestLoader::parseManifestJson(const QByteArray &jsonBytes,
                                       QVector<AgentManifestEntry> *outEntries,
                                       QStringList *warnings) {
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        if (warnings) {
            warnings->append(QStringLiteral("manifest JSON parse error: ") + err.errorString());
        }
        return false;
    }

    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("schema_version")).toInt(0) != 1) {
        if (warnings) {
            warnings->append(QStringLiteral("unsupported manifest schema_version (expected 1)"));
        }
        return false;
    }

    const QJsonArray agents = root.value(QStringLiteral("agents")).toArray();
    for (const QJsonValue &val : agents) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject obj = val.toObject();
        const int entrySchema = obj.value(QStringLiteral("schema_version")).toInt(1);
        const QString id = obj.value(QStringLiteral("id")).toString().trimmed();
        const QString name = obj.value(QStringLiteral("name")).toString().trimmed();
        const QString binary = obj.value(QStringLiteral("binary")).toString().trimmed();
        const QStringList launchCmd = jsonToStringList(obj.value(QStringLiteral("launch_cmd")).toArray());
        const QString tier = obj.value(QStringLiteral("adapter_tier")).toString(QStringLiteral("C"));

        if (entrySchema != 1 || id.isEmpty() || name.isEmpty() || binary.isEmpty() ||
            launchCmd.isEmpty() ||
            (tier != QLatin1String("A") && tier != QLatin1String("B") && tier != QLatin1String("C"))) {
            if (warnings) {
                warnings->append(QStringLiteral("skipped invalid manifest entry: ") +
                                 (id.isEmpty() ? QStringLiteral("<missing id>") : id));
            }
            continue;
        }

        AgentManifestEntry entry;
        entry.schemaVersion = entrySchema;
        entry.id = id;
        entry.name = name;
        entry.binary = binary;
        const QStringList verArgs = jsonToStringList(obj.value(QStringLiteral("version_args")).toArray());
        if (!verArgs.isEmpty()) {
            entry.versionArgs = verArgs;
        }
        const QColor color(obj.value(QStringLiteral("accent_color")).toString());
        if (color.isValid()) {
            entry.accentColor = color;
        }
        entry.monogram = obj.value(QStringLiteral("monogram")).toString();
        if (entry.monogram.isEmpty()) {
            entry.monogram = id.left(2).toUpper();
        }
        entry.iconLookup = jsonToStringList(obj.value(QStringLiteral("icon_lookup")).toArray());
        if (entry.iconLookup.isEmpty()) {
            entry.iconLookup = {QStringLiteral("omarchy-agent-") + id, id};
        }
        entry.launchCmd = launchCmd;
        entry.resumeCmd = jsonToStringList(obj.value(QStringLiteral("resume_cmd")).toArray());
        entry.adapterTier = tier;
        const QString promptMode =
            obj.value(QStringLiteral("prompt_mode")).toString(QStringLiteral("stdin"));
        entry.promptMode = (promptMode == QLatin1String("arg")) ? QStringLiteral("arg")
                                                                 : QStringLiteral("stdin");
        entry.streamCmd = jsonToStringList(obj.value(QStringLiteral("stream_cmd")).toArray());
        entry.streamResumeArgs =
            jsonToStringList(obj.value(QStringLiteral("stream_resume_args")).toArray());

        if (obj.contains(QStringLiteral("stats")) && obj.value(QStringLiteral("stats")).isObject()) {
            const QJsonObject st = obj.value(QStringLiteral("stats")).toObject();
            entry.stats.maxHp = std::max(40, st.value(QStringLiteral("hp")).toInt(100));
            entry.stats.atk = std::max(5, st.value(QStringLiteral("atk")).toInt(18));
            entry.stats.spd = std::clamp(st.value(QStringLiteral("spd")).toDouble(1.15), 0.5, 2.5);
        }
        if (obj.contains(QStringLiteral("lore")) && obj.value(QStringLiteral("lore")).isObject()) {
            const QJsonObject lo = obj.value(QStringLiteral("lore")).toObject();
            entry.lore.origin = lo.value(QStringLiteral("origin")).toString();
            entry.lore.personality =
                lo.value(QStringLiteral("personality")).toString(QStringLiteral("calm"));
            entry.lore.signatureTool =
                lo.value(QStringLiteral("signature_tool")).toString(QStringLiteral("terminal"));
            entry.lore.rivals = jsonToStringList(lo.value(QStringLiteral("rivals")).toArray());
            entry.lore.allies = jsonToStringList(lo.value(QStringLiteral("allies")).toArray());
            entry.lore.special = lo.value(QStringLiteral("special")).toString();
        }
        const QJsonArray abArr = obj.value(QStringLiteral("abilities")).toArray();
        for (const QJsonValue &av : abArr) {
            if (!av.isObject()) {
                continue;
            }
            const QJsonObject ao = av.toObject();
            AgentAbility ab;
            ab.name = ao.value(QStringLiteral("name")).toString().trimmed();
            if (ab.name.isEmpty()) {
                continue;
            }
            ab.kind = ao.value(QStringLiteral("kind")).toString(QStringLiteral("projectile"));
            ab.damage = std::max(1, ao.value(QStringLiteral("damage")).toInt(14));
            ab.knockback = std::max(0.0, ao.value(QStringLiteral("knockback")).toDouble(320.0));
            ab.cooldownMs = std::max(400, ao.value(QStringLiteral("cooldown_ms")).toInt(2400));
            const QColor ac(ao.value(QStringLiteral("color")).toString());
            ab.color = ac.isValid() ? ac : entry.accentColor;
            entry.abilities.append(ab);
        }
        if (entry.abilities.isEmpty()) {
            entry.abilities.append(
                {QStringLiteral("Strike"), QStringLiteral("dash"), entry.stats.atk, 300.0, 1800,
                 entry.accentColor});
        }

        outEntries->append(entry);
    }
    return true;
}

QVector<AgentManifestEntry> ManifestLoader::loadCatalog(const QString &bundledPath,
                                                        const QString &userOverridePath,
                                                        const QString &pathEnv,
                                                        QStringList *warnings) {
    QVector<AgentManifestEntry> baseEntries;
    QFile baseFile(bundledPath);
    if (baseFile.open(QIODevice::ReadOnly)) {
        parseManifestJson(baseFile.readAll(), &baseEntries, warnings);
    } else if (warnings) {
        warnings->append(QStringLiteral("could not open bundled manifest: ") + bundledPath);
    }

    // Merge optional user override by id (whole-entry replacement).
    if (!userOverridePath.isEmpty() && QFileInfo::exists(userOverridePath)) {
        QFile userFile(userOverridePath);
        if (userFile.open(QIODevice::ReadOnly)) {
            QVector<AgentManifestEntry> overrides;
            if (parseManifestJson(userFile.readAll(), &overrides, warnings)) {
                for (const AgentManifestEntry &ov : overrides) {
                    bool replaced = false;
                    for (AgentManifestEntry &existing : baseEntries) {
                        if (existing.id == ov.id) {
                            existing = ov;
                            replaced = true;
                            break;
                        }
                    }
                    if (!replaced) {
                        baseEntries.append(ov);
                    }
                }
            }
        }
    }

    for (AgentManifestEntry &entry : baseEntries) {
        entry.resolvedBinary = findBinaryInPath(entry.binary, pathEnv);
        entry.installed = !entry.resolvedBinary.isEmpty();
        QStringList lookupWithSprite;
        lookupWithSprite.append(entry.id);
        lookupWithSprite.append(entry.iconLookup);
        entry.resolvedIcon = IconTextureProvider::resolveLocalIcon(lookupWithSprite);
    }
    return baseEntries;
}
