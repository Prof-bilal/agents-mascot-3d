#include "PtyTerminal.h"

#include <QSignalSpy>
#include <QtTest/QtTest>

class TestPty : public QObject {
    Q_OBJECT

private slots:
    void runsCommandCapturesAnsiOutputAndExits();
    void stopsLongRunningProcessCleanly();
};

void TestPty::runsCommandCapturesAnsiOutputAndExits() {
    PtyTerminal term;
    term.setSize(QSizeF(640, 360));

    QSignalSpy exitSpy(&term, &PtyTerminal::exited);
    QVERIFY(term.startCommand(
        QStringLiteral("/bin/sh"),
        {QStringLiteral("-c"), QStringLiteral("printf '\\033[32mHELLO_PTY_OK\\033[0m\\n'")},
        QStringLiteral("/tmp")));

    QVERIFY(exitSpy.wait(4000));
    QCOMPARE(exitSpy.at(0).at(0).toInt(), 0);
    QVERIFY(term.screenText().contains(QStringLiteral("HELLO_PTY_OK")));
    QVERIFY(!term.isRunning());
}

void TestPty::stopsLongRunningProcessCleanly() {
    PtyTerminal term;
    term.setSize(QSizeF(640, 360));

    QVERIFY(term.startCommand(QStringLiteral("/bin/sleep"), {QStringLiteral("30")},
                              QStringLiteral("/tmp")));
    QVERIFY(term.isRunning());
    term.stop();
    QVERIFY(!term.isRunning());
}

QTEST_MAIN(TestPty)
#include "test_pty.moc"
