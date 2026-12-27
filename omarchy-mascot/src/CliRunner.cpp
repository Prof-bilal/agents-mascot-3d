#include "CliRunner.h"

#include <QDir>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <cstdio>

#include <csignal>
#include <sys/prctl.h>
#include <unistd.h>

CliRunner::CliRunner(QObject *parent) : QObject(parent) {
    m_activeCwd = QDir::homePath();
    m_pathEnv = qEnvironmentVariable("PATH");
}

CliRunner::~CliRunner() { stop(); }

void CliRunner::setCatalog(const QVector<AgentManifestEntry> &entries) { m_catalog = entries; }

void CliRunner::setLoginPath(const QString &pathEnv) { m_pathEnv = pathEnv; }

void CliRunner::setDebugLogging(bool enabled, bool logPrompts) {
    m_debug = enabled;
    m_logPrompts = logPrompts;
}

const AgentManifestEntry *CliRunner::findEntry(const QString &agentId) const {
    for (const AgentManifestEntry &e : m_catalog) {
        if (e.id == agentId) {
            return &e;
        }
    }
    return nullptr;
}

QString CliRunner::activeAgentName() const {
    const auto *e = findEntry(m_activeAgentId);
    return e ? e->name : m_activeAgentId;
}

QString CliRunner::activeTier() const {
    const auto *e = findEntry(m_activeAgentId);
    return e ? e->adapterTier : QStringLiteral("C");
}

QString CliRunner::activeLaunchProgram() const {
    const auto *e = findEntry(m_activeAgentId);
    if (!e) {
        return {};
    }
    if (!e->resolvedBinary.isEmpty()) {
        return e->resolvedBinary;
    }
    return e->launchCmd.isEmpty() ? e->binary : e->launchCmd.first();
}

QStringList CliRunner::activeLaunchArgs() const {
    const auto *e = findEntry(m_activeAgentId);
    if (!e || e->launchCmd.size() <= 1) {
        return {};
    }
    return e->launchCmd.mid(1);
}

QString CliRunner::canonicalCwd(const QString &cwd) {
    const QString trimmed = cwd.trimmed();
    if (trimmed.isEmpty()) {
        return QDir::homePath();
    }
    const QFileInfo fi(trimmed);
    if (fi.exists() && fi.isDir()) {
        return fi.canonicalFilePath();
    }
    return QDir::cleanPath(fi.absoluteFilePath());
}

void CliRunner::setActiveCwd(const QString &cwd) {
    if (m_running) {
        return; // Prevent changing cwd mid-turn.
    }
    const QString canon = canonicalCwd(cwd);
    if (canon != m_activeCwd) {
        m_activeCwd = canon;
        emit activeCwdChanged();
        emit activeSessionChanged();
    }
}

QString CliRunner::sessionFor(const QString &agentId, const QString &cwd) const {
    return m_sessions.value(agentId + QLatin1Char('\n') + canonicalCwd(cwd));
}

QString CliRunner::activeSessionId() const { return sessionFor(m_activeAgentId, m_activeCwd); }

bool CliRunner::isValidSessionId(const QString &sessionId) {
    if (sessionId.isEmpty() || sessionId.startsWith(QLatin1Char('-'))) {
        return false;
    }
    static const QRegularExpression kAllowRe(QStringLiteral(R"(^[A-Za-z0-9._:-]+$)"));
    return kAllowRe.match(sessionId).hasMatch();
}

QStringList CliRunner::substituteArgs(const QStringList &tmpl, const QString &prompt,
                                      const QString &sessionId, bool *ok) {
    if (ok) {
        *ok = true;
    }
    QStringList out;
    out.reserve(tmpl.size());
    for (const QString &token : tmpl) {
        if (token == QLatin1String("{prompt}")) {
            out.append(prompt);
        } else if (token == QLatin1String("{session_id}")) {
            if (!isValidSessionId(sessionId)) {
                if (ok) {
                    *ok = false;
                }
                return {};
            }
            out.append(sessionId);
        } else {
            out.append(token);
        }
    }
    return out;
}

QStringList CliRunner::buildTerminalCommand(const QString &terminalBin, const QString &cwd,
                                            const QStringList &innerCmd) {
    const QString base = QFileInfo(terminalBin).fileName().toLower();
    QStringList args;
    if (base == QLatin1String("ghostty")) {
        args << QStringLiteral("--working-directory=") + cwd << QStringLiteral("-e");
    } else if (base == QLatin1String("kitty")) {
        args << QStringLiteral("--directory") << cwd << QStringLiteral("--");
    } else if (base == QLatin1String("alacritty")) {
        args << QStringLiteral("--working-directory") << cwd << QStringLiteral("-e");
    } else if (base == QLatin1String("foot")) {
        args << QStringLiteral("-D") << cwd << QStringLiteral("--");
    } else if (base == QLatin1String("wezterm")) {
        args << QStringLiteral("start") << QStringLiteral("--cwd") << cwd << QStringLiteral("--");
    } else {
        args << QStringLiteral("-e");
    }
    args.append(innerCmd);
    return args;
}

void CliRunner::selectAgent(const QString &agentId) {
    if (m_running) {
        stop();
    }
    if (m_activeAgentId == agentId) {
        return;
    }
    m_activeAgentId = agentId;
    m_output.clear();
    m_lastPrompt.clear();
    m_stdoutBuf.clear();
    m_usingRawFallback = false;
    setStatus(QString());
    emit activeAgentChanged();
    emit activeSessionChanged();
    emit outputChanged();
}

void CliRunner::newSession() {
    if (m_running) {
        stop();
    }
    m_sessions.remove(m_activeAgentId + QLatin1Char('\n') + canonicalCwd(m_activeCwd));
    m_output.clear();
    m_lastPrompt.clear();
    setStatus(QStringLiteral("New session"));
    emit activeSessionChanged();
    emit outputChanged();
}

void CliRunner::appendOutput(const QString &chunk) {
    if (chunk.isEmpty()) {
        return;
    }
    m_output.append(chunk);
    if (m_output.size() > kMaxTailChars) {
        m_output = m_output.right(kMaxTailChars);
    }
    emit outputChanged();
}

void CliRunner::setStatus(const QString &msg) {
    if (m_status != msg) {
        m_status = msg;
        emit statusChanged();
    }
}

void CliRunner::sendPrompt(const QString &prompt) {
    if (m_running) {
        return;
    }
    const AgentManifestEntry *entry = findEntry(m_activeAgentId);
    if (!entry) {
        setStatus(QStringLiteral("No agent selected"));
        return;
    }
    if (entry->adapterTier == QLatin1String("C") || entry->streamCmd.isEmpty()) {
        m_lastPrompt = prompt;
        setStatus(QStringLiteral("Terminal-only CLI — opening in terminal"));
        openInTerminal();
        return;
    }

    const QString trimmed = prompt.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    if (entry->promptMode == QLatin1String("arg") &&
        trimmed.toUtf8().size() > kMaxArgPromptBytes) {
        setStatus(QStringLiteral("Prompt exceeds 64 KB — use Open in Terminal"));
        return;
    }

    const QString cwd = canonicalCwd(m_activeCwd);
    const QString existingSession = sessionFor(entry->id, cwd);
    QStringList cmdTemplate = entry->streamCmd;
    if (!existingSession.isEmpty() && !entry->streamResumeArgs.isEmpty() &&
        isValidSessionId(existingSession)) {
        cmdTemplate.append(entry->streamResumeArgs);
    }

    bool ok = false;
    const QStringList fullArgs = substituteArgs(cmdTemplate, trimmed, existingSession, &ok);
    if (!ok || fullArgs.isEmpty()) {
        setStatus(QStringLiteral("Invalid command or session ID"));
        return;
    }

    const QString program =
        !entry->resolvedBinary.isEmpty() ? entry->resolvedBinary : fullArgs.first();
    const QStringList args = fullArgs.mid(1);

    m_lastPrompt = trimmed;
    m_output.clear();
    m_stdoutBuf.clear();
    m_claudeAdapter.reset();
    m_rawAdapter.reset();
    m_usingRawFallback = (entry->adapterTier != QLatin1String("A") ||
                          entry->id != QLatin1String("claude"));
    emit outputChanged();

    m_process = std::make_unique<QProcess>();
    m_process->setWorkingDirectory(cwd);
    m_process->setProcessChannelMode(QProcess::SeparateChannels);

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    if (!m_pathEnv.isEmpty()) {
        env.insert(QStringLiteral("PATH"), m_pathEnv);
    }
    m_process->setProcessEnvironment(env);

    // Async-signal-safe fork-race guard + new process group for clean -pgid kill.
    const pid_t parentPid = ::getpid();
    m_process->setChildProcessModifier([parentPid]() {
        ::setsid();
        ::prctl(PR_SET_PDEATHSIG, SIGTERM);
        if (::getppid() != parentPid) {
            ::_exit(1);
        }
    });

    connect(m_process.get(), &QProcess::readyReadStandardOutput, this, [this]() {
        if (m_process) {
            processStdoutChunk(m_process->readAllStandardOutput());
        }
    });
    // Continuously drain stderr to avoid 64 KB pipe deadlock.
    connect(m_process.get(), &QProcess::readyReadStandardError, this, [this]() {
        if (m_process) {
            const QByteArray err = m_process->readAllStandardError();
            if (!err.isEmpty()) {
                appendOutput(m_rawAdapter.stripAnsiChunk(err));
            }
        }
    });
    connect(m_process.get(), qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int exitCode, QProcess::ExitStatus) {
                if (!m_stdoutBuf.isEmpty()) {
                    flushStdoutLine(m_stdoutBuf);
                    m_stdoutBuf.clear();
                }
                m_running = false;
                m_childPgid = 0;
                emit runningChanged();
                setStatus(exitCode == 0 ? QStringLiteral("Done")
                                        : QStringLiteral("Exited (%1) — Open in Terminal if needed")
                                              .arg(exitCode));
                if (m_debug) {
                    std::fprintf(stderr, "[omarchy-mascot] cli finished agent=%s code=%d\n",
                                 m_activeAgentId.toLocal8Bit().constData(), exitCode);
                }
                emit finished(exitCode);
            });

    if (m_debug) {
        std::fprintf(stderr, "[omarchy-mascot] exec agent=%s bin=%s cwd=%s mode=%s%s\n",
                     entry->id.toLocal8Bit().constData(), program.toLocal8Bit().constData(),
                     cwd.toLocal8Bit().constData(), entry->promptMode.toLocal8Bit().constData(),
                     m_logPrompts ? " (prompt logged)" : "");
    }

    m_process->start(program, args);
    if (!m_process->waitForStarted(2000)) {
        setStatus(QStringLiteral("Failed to launch ") + program);
        m_process.reset();
        return;
    }

    m_childPgid = m_process->processId();
    if (entry->promptMode == QLatin1String("stdin")) {
        m_process->write(trimmed.toUtf8());
        m_process->write("\n");
    }
    m_process->closeWriteChannel();

    m_running = true;
    emit runningChanged();
    setStatus(m_usingRawFallback ? QStringLiteral("Running (raw output)…")
                                 : QStringLiteral("Streaming…"));
}

void CliRunner::processStdoutChunk(const QByteArray &chunk) {
    if (m_usingRawFallback) {
        appendOutput(m_rawAdapter.stripAnsiChunk(chunk));
        return;
    }
    m_stdoutBuf.append(chunk);
    int nl = m_stdoutBuf.indexOf('\n');
    while (nl >= 0) {
        const QByteArray line = m_stdoutBuf.left(nl);
        m_stdoutBuf.remove(0, nl + 1);
        flushStdoutLine(line);
        nl = m_stdoutBuf.indexOf('\n');
    }
    if (m_stdoutBuf.size() > kMaxLineBytes) {
        // Line cap exceeded — degrade to raw tail for this turn.
        m_usingRawFallback = true;
        appendOutput(m_rawAdapter.stripAnsiChunk(m_stdoutBuf));
        m_stdoutBuf.clear();
    }
}

void CliRunner::flushStdoutLine(const QByteArray &line) {
    if (m_usingRawFallback) {
        appendOutput(m_rawAdapter.stripAnsiChunk(line) + QLatin1Char('\n'));
        return;
    }
    const auto events = m_claudeAdapter.parseLine(line);
    if (m_claudeAdapter.sawParseError()) {
        // Degrade automatically to Tier B raw tail on unexpected schema.
        m_usingRawFallback = true;
        setStatus(QStringLiteral("Structured parse failed — raw output"));
        appendOutput(m_rawAdapter.stripAnsiChunk(line) + QLatin1Char('\n'));
        return;
    }
    for (const StreamEvent &ev : events) {
        if (ev.kind == StreamEvent::Kind::SessionId && isValidSessionId(ev.sessionId)) {
            m_sessions.insert(m_activeAgentId + QLatin1Char('\n') + canonicalCwd(m_activeCwd),
                              ev.sessionId);
            emit activeSessionChanged();
        } else if (ev.kind == StreamEvent::Kind::Text || ev.kind == StreamEvent::Kind::Error) {
            appendOutput(ev.text);
        }
    }
}

void CliRunner::terminateProcessGroup(int graceMs) {
    if (!m_process) {
        return;
    }
    const qint64 pgid = m_childPgid > 0 ? m_childPgid : m_process->processId();
    if (pgid > 0) {
        ::kill(-static_cast<pid_t>(pgid), SIGTERM);
    }
    if (!m_process->waitForFinished(graceMs)) {
        if (pgid > 0) {
            ::kill(-static_cast<pid_t>(pgid), SIGKILL);
        }
        m_process->waitForFinished(500);
    }
    m_process.reset();
    m_childPgid = 0;
    if (m_running) {
        m_running = false;
        emit runningChanged();
    }
}

void CliRunner::stop() {
    if (m_process) {
        terminateProcessGroup(kStopGraceMs);
        setStatus(QStringLiteral("Stopped"));
    }
}

void CliRunner::openInTerminal() {
    const AgentManifestEntry *entry = findEntry(m_activeAgentId);
    if (!entry) {
        return;
    }

    // Stop active run and wait for PGID exit to avoid session-lock races.
    terminateProcessGroup(kStopGraceMs);

    const QString cwd = canonicalCwd(m_activeCwd);
    const QString sid = sessionFor(entry->id, cwd);
    QStringList innerCmd = entry->launchCmd;
    if (!sid.isEmpty() && !entry->resumeCmd.isEmpty() && isValidSessionId(sid)) {
        bool ok = false;
        const QStringList resumed = substituteArgs(entry->resumeCmd, QString(), sid, &ok);
        if (ok && !resumed.isEmpty()) {
            innerCmd = resumed;
        }
    }
    if (!entry->resolvedBinary.isEmpty() && !innerCmd.isEmpty()) {
        innerCmd[0] = entry->resolvedBinary;
    }

    QString terminal = qEnvironmentVariable("TERMINAL");
    if (terminal.isEmpty()) {
        for (const QString &candidate : {QStringLiteral("ghostty"), QStringLiteral("kitty"),
                                         QStringLiteral("alacritty"), QStringLiteral("foot"),
                                         QStringLiteral("xterm")}) {
            const QString found = ManifestLoader::findBinaryInPath(candidate, m_pathEnv);
            if (!found.isEmpty()) {
                terminal = found;
                break;
            }
        }
    } else if (!QDir::isAbsolutePath(terminal)) {
        const QString found = ManifestLoader::findBinaryInPath(terminal, m_pathEnv);
        if (!found.isEmpty()) {
            terminal = found;
        }
    }

    if (terminal.isEmpty()) {
        setStatus(QStringLiteral("No terminal found ($TERMINAL unset)"));
        return;
    }

    const QStringList termArgs = buildTerminalCommand(terminal, cwd, innerCmd);
    if (QProcess::startDetached(terminal, termArgs, cwd)) {
        setStatus(sid.isEmpty() ? QStringLiteral("Opened in terminal")
                                : QStringLiteral("Resumed %1 in terminal").arg(sid.left(8)));
    } else {
        setStatus(QStringLiteral("Failed to spawn terminal: ") + terminal);
    }
}
