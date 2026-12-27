#include "adapters/ClaudeCodeAdapter.h"
#include "adapters/RawTailAdapter.h"

#include <QFile>
#include <QtTest/QtTest>

class TestAdapters : public QObject {
    Q_OBJECT

private slots:
    void parsesClaudeBasicFixture();
    void flagsMalformedFixtureForFallback();
    void rawAdapterStripsSplitAnsiSequences();
};

void TestAdapters::parsesClaudeBasicFixture() {
    QFile f(QStringLiteral(TEST_FIXTURES_DIR "/claude_basic.jsonl"));
    QVERIFY(f.open(QIODevice::ReadOnly));

    ClaudeCodeAdapter adapter;
    QString sessionId;
    QString text;
    while (!f.atEnd()) {
        const auto events = adapter.parseLine(f.readLine());
        for (const StreamEvent &ev : events) {
            if (ev.kind == StreamEvent::Kind::SessionId) {
                sessionId = ev.sessionId;
            } else if (ev.kind == StreamEvent::Kind::Text) {
                text += ev.text;
            }
        }
    }

    QVERIFY(!adapter.sawParseError());
    QCOMPARE(sessionId, QStringLiteral("sess-abc-123"));
    QCOMPARE(text, QStringLiteral("Hello from Claude!"));
}

void TestAdapters::flagsMalformedFixtureForFallback() {
    QFile f(QStringLiteral(TEST_FIXTURES_DIR "/claude_malformed.jsonl"));
    QVERIFY(f.open(QIODevice::ReadOnly));

    ClaudeCodeAdapter adapter;
    const auto first = adapter.parseLine(f.readLine());
    QVERIFY(adapter.sawParseError());
    QCOMPARE(first.size(), 1);
    QCOMPARE(first.at(0).kind, StreamEvent::Kind::Error);
}

void TestAdapters::rawAdapterStripsSplitAnsiSequences() {
    RawTailAdapter adapter;
    // Split CSI color code "\x1b[31m" across two read chunks.
    const QString a = adapter.stripAnsiChunk("hi \x1b[3");
    const QString b = adapter.stripAnsiChunk("1mworld\x1b[0m!");
    QCOMPARE(a + b, QStringLiteral("hi world!"));
}

QTEST_MAIN(TestAdapters)
#include "test_adapters.moc"
