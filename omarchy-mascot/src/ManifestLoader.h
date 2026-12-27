#pragma once

#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>

struct AgentAbility {
    QString name;
    QString kind{QStringLiteral("projectile")}; // dash | projectile | slam | beam | heal
    int damage = 14;
    qreal knockback = 320.0;
    int cooldownMs = 2400;
    QColor color{QStringLiteral("#89b4fa")};
};

struct AgentStats {
    int maxHp = 100;
    int atk = 18;
    qreal spd = 1.15;
};

struct AgentLore {
    QString origin;
    QString personality{QStringLiteral("calm")};
    QString signatureTool{QStringLiteral("terminal")};
    QStringList rivals;
    QStringList allies;
    QString special; // summon_haiku | astra_drone | swarm | bunny | fusion | freeze | parry | reflect | grill | roulette | gravity_pull | persistent
};

struct AgentManifestEntry {
    int schemaVersion = 1;
    QString id;
    QString name;
    QString binary;
    QStringList versionArgs{QStringLiteral("--version")};
    QColor accentColor{QStringLiteral("#89b4fa")};
    QString monogram;
    QStringList iconLookup;
    QStringList launchCmd;
    QStringList resumeCmd;
    QString adapterTier{QStringLiteral("C")}; // "A", "B", or "C"
    QString promptMode{QStringLiteral("stdin")}; // "stdin" or "arg"
    QStringList streamCmd;
    QStringList streamResumeArgs;

    AgentStats stats;
    AgentLore lore;
    QVector<AgentAbility> abilities;

    // Populated during discovery.
    QString resolvedBinary;
    QString resolvedIcon;
    bool installed = false;
};

class ManifestLoader {
public:
    static QString resolveLoginShellPath(int timeoutMs = 2000);
    static QString findBinaryInPath(const QString &binary, const QString &pathEnv);
    static QString defaultBundledManifestPath();
    static QString userOverrideManifestPath();

    static QVector<AgentManifestEntry> loadCatalog(const QString &bundledPath,
                                                   const QString &userOverridePath,
                                                   const QString &pathEnv,
                                                   QStringList *warnings = nullptr);
    static bool parseManifestJson(const QByteArray &jsonBytes,
                                  QVector<AgentManifestEntry> *outEntries,
                                  QStringList *warnings = nullptr);
};
