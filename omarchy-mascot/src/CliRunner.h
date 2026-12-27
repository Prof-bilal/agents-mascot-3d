#pragma once

#include "ManifestLoader.h"
#include "adapters/ClaudeCodeAdapter.h"
#include "adapters/RawTailAdapter.h"

#include <QHash>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QVector>
#include <memory>

class CliRunner : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)
    Q_PROPERTY(QString activeAgentId READ activeAgentId NOTIFY activeAgentChanged)
    Q_PROPERTY(QString activeAgentName READ activeAgentName NOTIFY activeAgentChanged)
    Q_PROPERTY(QString activeTier READ activeTier NOTIFY activeAgentChanged)
    Q_PROPERTY(QString activeCwd READ activeCwd WRITE setActiveCwd NOTIFY activeCwdChanged)
    Q_PROPERTY(QString activeSessionId READ activeSessionId NOTIFY activeSessionChanged)
    Q_PROPERTY(QString outputText READ outputText NOTIFY outputChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)

public:
    static constexpr int kMaxLineBytes = 256 * 1024;
    static constexpr int kMaxTailChars = 512 * 1024;
    static constexpr int kMaxArgPromptBytes = 64 * 1024;
    static constexpr int kStopGraceMs = 2000;

    explicit CliRunner(QObject *parent = nullptr);
    ~CliRunner() override;

    void setCatalog(const QVector<AgentManifestEntry> &entries);
    void setLoginPath(const QString &pathEnv);
    void setDebugLogging(bool enabled, bool logPrompts = false);

    bool isRunning() const { return m_running; }
    QString activeAgentId() const { return m_activeAgentId; }
    QString activeAgentName() const;
    QString activeTier() const;
    QString activeCwd() const { return m_activeCwd; }
    void setActiveCwd(const QString &cwd);
    QString activeSessionId() const;
    QString outputText() const { return m_output; }
    QString statusText() const { return m_status; }

    Q_INVOKABLE void selectAgent(const QString &agentId);
    Q_INVOKABLE void sendPrompt(const QString &prompt);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void newSession();
    Q_INVOKABLE void openInTerminal();
    Q_INVOKABLE QString activeLaunchProgram() const;
    Q_INVOKABLE QStringList activeLaunchArgs() const;
    Q_INVOKABLE QString loginPath() const { return m_pathEnv; }

    // Exposed for deterministic unit testing.
    static bool isValidSessionId(const QString &sessionId);
    static QString canonicalCwd(const QString &cwd);
    static QStringList substituteArgs(const QStringList &tmpl, const QString &prompt,
                                      const QString &sessionId, bool *ok = nullptr);
    static QStringList buildTerminalCommand(const QString &terminalBin, const QString &cwd,
                                            const QStringList &innerCmd);
    QString sessionFor(const QString &agentId, const QString &cwd) const;

signals:
    void runningChanged();
    void activeAgentChanged();
    void activeCwdChanged();
    void activeSessionChanged();
    void outputChanged();
    void statusChanged();
    void finished(int exitCode);

private:
    const AgentManifestEntry *findEntry(const QString &agentId) const;
    void appendOutput(const QString &chunk);
    void terminateProcessGroup(int graceMs);
    void processStdoutChunk(const QByteArray &chunk);
    void flushStdoutLine(const QByteArray &line);
    void setStatus(const QString &msg);

    QVector<AgentManifestEntry> m_catalog;
    QString m_pathEnv;
    QString m_activeAgentId;
    QString m_activeCwd;
    QString m_lastPrompt;
    QString m_output;
    QString m_status;
    QHash<QString, QString> m_sessions; // key: agentId + "\n" + canonicalCwd

    std::unique_ptr<QProcess> m_process;
    qint64 m_childPgid = 0;
    bool m_running = false;
    bool m_usingRawFallback = false;
    bool m_debug = false;
    bool m_logPrompts = false;
    QByteArray m_stdoutBuf;
    ClaudeCodeAdapter m_claudeAdapter;
    RawTailAdapter m_rawAdapter;
};
