#include "ManifestLoader.h"

#include <QSet>
#include <QTemporaryFile>
#include <QtTest/QtTest>

class TestManifest : public QObject {
    Q_OBJECT

private slots:
    void bundledCatalogHasTwentyValidEntries();
    void overrideReplacesEntryByIdAndSkipsInvalid();
};

void TestManifest::bundledCatalogHasTwentyValidEntries() {
    QStringList warnings;
    const auto catalog = ManifestLoader::loadCatalog(
        ManifestLoader::defaultBundledManifestPath(), QString(), QStringLiteral("/usr/bin"),
        &warnings);

    QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join("; ")));
    QCOMPARE(catalog.size(), 20);

    QSet<QString> ids;
    for (const AgentManifestEntry &e : catalog) {
        QVERIFY(!e.id.isEmpty());
        QVERIFY(!ids.contains(e.id));
        ids.insert(e.id);
        QVERIFY(!e.binary.isEmpty());
        QVERIFY(!e.launchCmd.isEmpty());
        QVERIFY(e.adapterTier == "A" || e.adapterTier == "B" || e.adapterTier == "C");
    }
}

void TestManifest::overrideReplacesEntryByIdAndSkipsInvalid() {
    QTemporaryFile overrideFile;
    QVERIFY(overrideFile.open());
    overrideFile.write(R"({
        "schema_version": 1,
        "agents": [
            {
                "id": "claude",
                "name": "Claude Custom",
                "binary": "claude",
                "launch_cmd": ["claude", "--verbose"],
                "adapter_tier": "A"
            },
            {
                "id": "bad-entry",
                "binary": "oops"
            }
        ]
    })");
    overrideFile.flush();

    QStringList warnings;
    const auto catalog = ManifestLoader::loadCatalog(
        ManifestLoader::defaultBundledManifestPath(), overrideFile.fileName(),
        QStringLiteral("/usr/bin"), &warnings);

    QCOMPARE(catalog.size(), 20);
    bool foundCustom = false;
    for (const AgentManifestEntry &e : catalog) {
        if (e.id == "claude") {
            foundCustom = (e.name == "Claude Custom" && e.launchCmd.size() == 2);
        }
    }
    QVERIFY(foundCustom);
    QVERIFY(!warnings.isEmpty());
}

QTEST_MAIN(TestManifest)
#include "test_manifest.moc"
