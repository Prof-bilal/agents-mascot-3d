#include "CliRunner.h"

#include <QFile>
#include <QSignalSpy>
#include <QtTest/QtTest>
#include <cerrno>
#include <csignal>

namespace {
bool isGoneOrZombie(pid_t pid) {
    if (::kill(pid, 0) == -1 && errno == ESRCH) {
        return true;
    }
    QFile statFile(QStringLiteral("/proc/%1/stat").arg(pid));
    if (!statFile.open(QIODevice::ReadOnly)) {
        return true;
    }
    const QByteArray data = statFile.readAll();
    const int rparen = data.lastIndexOf(')');
    if (rparen >= 0 && rparen + 2 < data.size()) {
        return data.at(rparen + 2) == 'Z';
    }
    return false;
}
} // namespace

class TestRunner : public QObject {
    Q_OBJECT

private slots:
    void rejectsOptionInjectionSessionIds();
    void canonicalizesCwd();
    void streamsClaudeMockAndCapturesSession();
    void drainsLargeStderrWithoutDeadlock();
    void terminatesGrandchildProcessGroup();
};

void TestRunner::rejectsOptionInjectionSessionIds() {
    QVERIFY(CliRunner::isValidSessionId(QStringLiteral("sess-123_abc:v1.0")));
    QVERIFY(!CliRunner::isValidSessionId(QStringLiteral("--dangerously-skip-permissions")));
    QVERIFY(!CliRunner::isValidSessionId(QStringLiteral("-h")));
    QVERIFY(!CliRunner::isValidSessionId(QStringLiteral("bad id with spaces")));
    QVERIFY(!CliRunner::isValidSessionId(QString()));

    bool ok = true;
    CliRunner::substituteArgs({QStringLiteral("--resume"), QStringLiteral("{session_id}")},
                              QString(), QStringLiteral("--evil"), &ok);
    QVERIFY(!ok);
}

void TestRunner::canonicalizesCwd() {
    QCOMPARE(CliRunner::canonicalCwd(QStringLiteral("/tmp/")),
             CliRunner::canonicalCwd(QStringLiteral("/tmp")));
}

void TestRunner::streamsClaudeMockAndCapturesSession() {
    AgentManifestEntry entry;
    entry.id = QStringLiteral("claude");
    entry.name = QStringLiteral("Claude Mock");
    entry.binary = QStringLiteral("python3");
    entry.resolvedBinary = QStringLiteral("/usr/bin/python3");
    entry.adapterTier = QStringLiteral("A");
    entry.promptMode = QStringLiteral("stdin");
    entry.launchCmd = {QStringLiteral("python3"), QStringLiteral(TEST_MOCK_CLI),
                       QStringLiteral("claude_mock")};
    entry.streamCmd = entry.launchCmd;

    CliRunner runner;
    runner.setCatalog({entry});
    runner.setActiveCwd(QStringLiteral("/tmp"));
    runner.selectAgent(QStringLiteral("claude"));

    QSignalSpy doneSpy(&runner, &CliRunner::finished);
    runner.sendPrompt(QStringLiteral("hello world"));
    QVERIFY(doneSpy.wait(5000));
    QCOMPARE(doneSpy.at(0).at(0).toInt(), 0);
    QCOMPARE(runner.sessionFor(QStringLiteral("claude"), QStringLiteral("/tmp")),
             QStringLiteral("mock-sess-42"));
    QVERIFY(runner.outputText().contains(QStringLiteral("ECHO:hello world")));
}

void TestRunner::drainsLargeStderrWithoutDeadlock() {
    AgentManifestEntry entry;
    entry.id = QStringLiteral("flood");
    entry.name = QStringLiteral("Flood Mock");
    entry.binary = QStringLiteral("python3");
    entry.resolvedBinary = QStringLiteral("/usr/bin/python3");
    entry.adapterTier = QStringLiteral("B");
    entry.promptMode = QStringLiteral("stdin");
    entry.launchCmd = {QStringLiteral("python3"), QStringLiteral(TEST_MOCK_CLI),
                       QStringLiteral("stderr_flood")};
    entry.streamCmd = entry.launchCmd;

    CliRunner runner;
    runner.setCatalog({entry});
    runner.selectAgent(QStringLiteral("flood"));

    QSignalSpy doneSpy(&runner, &CliRunner::finished);
    runner.sendPrompt(QStringLiteral("go"));
    QVERIFY(doneSpy.wait(5000));
    QCOMPARE(doneSpy.at(0).at(0).toInt(), 0);
    QVERIFY(runner.outputText().contains(QStringLiteral("DONE_FLOOD")));
}

void TestRunner::terminatesGrandchildProcessGroup() {
    AgentManifestEntry entry;
    entry.id = QStringLiteral("pgid");
    entry.name = QStringLiteral("PGID Mock");
    entry.binary = QStringLiteral("python3");
    entry.resolvedBinary = QStringLiteral("/usr/bin/python3");
    entry.adapterTier = QStringLiteral("B");
    entry.promptMode = QStringLiteral("stdin");
    entry.launchCmd = {QStringLiteral("python3"), QStringLiteral(TEST_MOCK_CLI),
                       QStringLiteral("spawn_sleep")};
    entry.streamCmd = entry.launchCmd;

    CliRunner runner;
    runner.setCatalog({entry});
    runner.selectAgent(QStringLiteral("pgid"));
    runner.sendPrompt(QStringLiteral("start"));

    QTRY_VERIFY_WITH_TIMEOUT(runner.outputText().contains(QStringLiteral("GRANDCHILD_PID:")),
                             5000);
    const QString out = runner.outputText();
    const int idx = out.indexOf(QStringLiteral("GRANDCHILD_PID:"));
    const int end = out.indexOf(QLatin1Char('\n'), idx);
    const qint64 grandchildPid =
        out.mid(idx + 15, end > idx ? end - (idx + 15) : -1).trimmed().toLongLong();
    QVERIFY(grandchildPid > 0);

    runner.stop();
    QTRY_VERIFY_WITH_TIMEOUT(isGoneOrZombie(static_cast<pid_t>(grandchildPid)), 3000);
}

QTEST_MAIN(TestRunner)
#include "test_runner.moc"
