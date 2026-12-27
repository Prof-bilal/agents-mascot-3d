#include "IconTextureProvider.h"

#include <QTemporaryFile>
#include <QtTest/QtTest>

class TestIconPillow : public QObject {
    Q_OBJECT

private slots:
    void rendersMonogramPillowWithTransparentCorners();
    void fallsBackGracefullyOnCorruptIconFile();
    void respectsRequestedSizeClamp();
};

void TestIconPillow::rendersMonogramPillowWithTransparentCorners() {
    IconSpec spec;
    spec.monogram = QStringLiteral("CC");
    spec.accentColor = QColor(QStringLiteral("#D97757"));

    const QImage img = IconTextureProvider::renderSdfPillow(spec, 128);
    QCOMPARE(img.width(), 128);
    QCOMPARE(img.height(), 128);
    // Corners outside SDF rounded box must be transparent.
    QCOMPARE(qAlpha(img.pixel(0, 0)), 0);
    QCOMPARE(qAlpha(img.pixel(127, 127)), 0);
    // Center pixel must be opaque.
    QCOMPARE(qAlpha(img.pixel(64, 64)), 255);
}

void TestIconPillow::fallsBackGracefullyOnCorruptIconFile() {
    QTemporaryFile corrupt(QStringLiteral("XXXXXX.svg"));
    QVERIFY(corrupt.open());
    corrupt.write("not valid svg content");
    corrupt.flush();

    IconSpec spec;
    spec.monogram = QStringLiteral("CX");
    spec.accentColor = QColor(QStringLiteral("#10A37F"));
    spec.filePath = corrupt.fileName();

    const QImage img = IconTextureProvider::renderSdfPillow(spec, 96);
    QCOMPARE(img.size(), QSize(96, 96));
    QCOMPARE(qAlpha(img.pixel(48, 48)), 255);
}

void TestIconPillow::respectsRequestedSizeClamp() {
    IconTextureProvider provider;
    provider.registerIcon(QStringLiteral("gemini"),
                          {QStringLiteral("GM"), QColor(QStringLiteral("#4E8DF5")), {}});

    QSize outSize;
    const QImage smallImg = provider.requestImage(QStringLiteral("gemini"), &outSize, QSize(16, 16));
    QCOMPARE(smallImg.width(), 64);
    QCOMPARE(outSize, QSize(64, 64));

    const QImage bigImg =
        provider.requestImage(QStringLiteral("gemini"), &outSize, QSize(2048, 2048));
    QCOMPARE(bigImg.width(), 512);
    QCOMPARE(outSize, QSize(512, 512));
}

QTEST_MAIN(TestIconPillow)
#include "test_icon_pillow.moc"
