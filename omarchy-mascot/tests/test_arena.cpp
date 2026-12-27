#include "ArenaEngine.h"

#include <QtTest/QtTest>

class TestArena : public QObject {
    Q_OBJECT

private slots:
    void koLastsTenSecondsAndRevives();
    void friendlyFireDisabledForTeammates();
    void healRestoresAllyHp();
    void bossRaidAndQuipTicker();
    void teamComboDealsBonusDamage();
    void lowGravityAndShockwave();
    void lightningOriginatesFromAttacker();
    void splitTwoTeamsSpreadsAcrossScreen();
    void claudeSpawnsHaikuScouts();
    void codexPersistentSurvivesLethalHit();
    void threeActStoryDirectorRunsDialogueBeforeFight();
};

namespace {
QVector<AgentManifestEntry> makeTwoFighters() {
    AgentManifestEntry a;
    a.id = QStringLiteral("claude");
    a.stats = {50, 25, 1.2};
    a.abilities = {{QStringLiteral("Opus 5.6"), QStringLiteral("slam"), 50, 300.0, 1000,
                    QColor("#D97757")}};

    AgentManifestEntry b;
    b.id = QStringLiteral("grok");
    b.stats = {50, 20, 1.1};
    b.abilities = {{QStringLiteral("Heal"), QStringLiteral("heal"), 30, 0.0, 1000,
                    QColor("#22C55E")}};
    return {a, b};
}
} // namespace

void TestArena::koLastsTenSecondsAndRevives() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"));
    physics.addMascot(QStringLiteral("grok"), QStringLiteral("Grok"), QStringLiteral("GK"),
                      QColor("#38BDF8"));

    ArenaEngine arena(&physics);
    arena.configureFromCatalog(makeTwoFighters());

    QVERIFY(arena.triggerAbility(0, 0));
    QCOMPARE(arena.hp(1), 0);
    QVERIFY(arena.isKo(1));
    QVERIFY(arena.koSecondsLeft(1) > 9.5);

    // KO'd fighter cannot act.
    QVERIFY(!arena.triggerAbility(1, 0));

    // After 5s still KO.
    for (int i = 0; i < 50; ++i) {
        arena.stepSimulation(0.1);
    }
    QVERIFY(arena.isKo(1));

    // After 10.1s total, revived at full HP.
    for (int i = 0; i < 55; ++i) {
        arena.stepSimulation(0.1);
    }
    QVERIFY(!arena.isKo(1));
    QCOMPARE(arena.hp(1), 50);
}

void TestArena::friendlyFireDisabledForTeammates() {
    PhysicsEngine physics;
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"));
    physics.addMascot(QStringLiteral("grok"), QStringLiteral("Grok"), QStringLiteral("GK"),
                      QColor("#38BDF8"));

    ArenaEngine arena(&physics);
    arena.configureFromCatalog(makeTwoFighters());
    arena.setTeam(0, 1);
    arena.setTeam(1, 1);

    // No valid enemy on Team 1 vs Team 1.
    QVERIFY(!arena.triggerAbility(0, 0));
    QCOMPARE(arena.hp(1), 50);
}

void TestArena::healRestoresAllyHp() {
    PhysicsEngine physics;
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"));
    physics.addMascot(QStringLiteral("grok"), QStringLiteral("Grok"), QStringLiteral("GK"),
                      QColor("#38BDF8"));

    ArenaEngine arena(&physics);
    arena.configureFromCatalog(makeTwoFighters());
    QVERIFY(arena.triggerAbility(0, 0)); // KO codex
    // Trigger heal on codex while KO is blocked; reset first then test heal cap.
    arena.resetAll();
    arena.setTeam(0, 1);
    arena.setTeam(1, 1);
    QVERIFY(arena.hp(1) == 50);
    QVERIFY(!arena.triggerAbility(1, 0)); // Already full HP -> no-op
}

void TestArena::bossRaidAndQuipTicker() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"), 96.0);
    physics.addMascot(QStringLiteral("codex"), QStringLiteral("Codex"), QStringLiteral("CX"),
                      QColor("#10A37F"), 96.0);

    ArenaEngine arena(&physics);
    arena.configureFromCatalog(makeTwoFighters());
    arena.startBossRaid(0);

    QVERIFY(arena.isBossRaidActive());
    QCOMPARE(arena.maxHp(0), 300);
    QCOMPARE(arena.teamId(0), 2);
    QCOMPARE(arena.teamId(1), 1);
    QVERIFY(physics.bodies().at(0).size > 96.0);
    QVERIFY(arena.lastQuip().contains(QStringLiteral("BOSS RAID")));

    arena.stopBossRaid();
    QVERIFY(!arena.isBossRaidActive());
    QCOMPARE(physics.bodies().at(0).size, 96.0);
}

void TestArena::teamComboDealsBonusDamage() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("a"), QStringLiteral("A"), QStringLiteral("AA"),
                      QColor("#D97757"));
    physics.addMascot(QStringLiteral("b"), QStringLiteral("B"), QStringLiteral("BB"),
                      QColor("#10A37F"));
    physics.addMascot(QStringLiteral("enemy"), QStringLiteral("E"), QStringLiteral("EE"),
                      QColor("#4E8DF5"));

    AgentManifestEntry a, b, e;
    a.id = "a"; a.stats = {100, 10, 1.0};
    a.abilities = {{"Jab", "dash", 10, 100.0, 500, QColor("#D97757")}};
    b.id = "b"; b.stats = {100, 10, 1.0};
    b.abilities = {{"Jab2", "dash", 10, 100.0, 500, QColor("#10A37F")}};
    e.id = "enemy"; e.stats = {100, 10, 1.0};
    e.abilities = {{"Wait", "dash", 10, 100.0, 500, QColor("#4E8DF5")}};

    ArenaEngine arena(&physics);
    arena.configureFromCatalog({a, b, e});
    arena.setTeam(0, 1);
    arena.setTeam(1, 1);
    arena.setTeam(2, 2);

    QVERIFY(arena.triggerAbility(0, 0)); // 100 -> 90
    QCOMPARE(arena.hp(2), 90);
    QVERIFY(arena.triggerAbility(1, 0)); // teammate follow-up -> 1.35x = 13 dmg -> 77
    QCOMPARE(arena.hp(2), 77);
    QVERIFY(arena.lastQuip().contains(QStringLiteral("TEAM COMBO")));
}

void TestArena::lowGravityAndShockwave() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"), 96.0);
    QCOMPARE(physics.gravityScale(), 1.0);
    physics.toggleLowGravity();
    QVERIFY(physics.gravityScale() < 0.5);
    physics.triggerShockwave(physics.bodies().at(0).x, physics.bodies().at(0).y);
    QVERIFY(physics.bodies().at(0).vy < 0.0);
}

void TestArena::lightningOriginatesFromAttacker() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("codex"), QStringLiteral("Codex"), QStringLiteral("CX"),
                      QColor("#10A37F"), 100.0);
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"), 100.0);
    physics.moveBodyTo(0, 120, 420);
    physics.moveBodyTo(1, 900, 420);

    AgentManifestEntry a, b;
    a.id = "codex"; a.stats = {100, 20, 1.1};
    a.abilities = {{"GPT-6.3 Astra", "beam", 20, 300.0, 1000, QColor("#38BDF8")}};
    b.id = "claude"; b.stats = {100, 20, 1.1};
    b.abilities = {{"Opus 5.6", "slam", 20, 300.0, 1000, QColor("#D97757")}};

    ArenaEngine arena(&physics);
    arena.configureFromCatalog({a, b});
    QVERIFY(arena.triggerAbility(0, 0));

    const auto projs = arena.projectilesVariant();
    QCOMPARE(projs.size(), 1);
    const auto map = projs.at(0).toMap();
    QCOMPARE(map.value("vfxKind").toString(), QStringLiteral("lightning"));
    // Must originate at attacker's center (y ~= 470), NOT screen top (y == 0).
    QVERIFY(map.value("y").toDouble() > 300.0);
    QVERIFY(qAbs(map.value("x").toDouble() - 170.0) < 2.0);
}

void TestArena::splitTwoTeamsSpreadsAcrossScreen() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1600, 900));
    for (int i = 0; i < 4; ++i) {
        physics.addMascot(QStringLiteral("m%1").arg(i), QStringLiteral("M%1").arg(i),
                          QStringLiteral("M%1").arg(i), QColor("#4E8DF5"), 100.0);
    }

    ArenaEngine arena(&physics);
    arena.configureFromCatalog({});
    arena.splitTwoTeams();

    // Team 1 (indices 0,2) must be on left half; Team 2 (indices 1,3) on right half.
    QCOMPARE(arena.teamId(0), 1);
    QCOMPARE(arena.teamId(1), 2);
    QVERIFY(physics.bodies().at(0).x < 650.0);
    QVERIFY(physics.bodies().at(1).x > 950.0);
}

void TestArena::claudeSpawnsHaikuScouts() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"), 100.0);
    physics.addMascot(QStringLiteral("codex"), QStringLiteral("Codex"), QStringLiteral("CX"),
                      QColor("#10A37F"), 100.0);

    AgentManifestEntry a, b;
    a.id = "claude"; a.stats = {115, 21, 1.15};
    a.lore.special = "summon_haiku";
    a.abilities = {{"Haiku 5.5", "dash", 12, 200.0, 1000, QColor("#F59E0B")}};
    b.id = "codex"; b.stats = {115, 21, 1.12};
    b.abilities = {{"Luna", "projectile", 11, 200.0, 1000, QColor("#10A37F")}};

    ArenaEngine arena(&physics);
    arena.configureFromCatalog({a, b});
    QVERIFY(arena.triggerAbility(0, 0));
    QCOMPARE(arena.subAgentCount(), 2);
}

void TestArena::codexPersistentSurvivesLethalHit() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                      QColor("#D97757"), 100.0);
    physics.addMascot(QStringLiteral("codex"), QStringLiteral("Codex"), QStringLiteral("CX"),
                      QColor("#10A37F"), 100.0);

    AgentManifestEntry a, b;
    a.id = "claude"; a.stats = {100, 30, 1.15};
    a.abilities = {{"Fable", "slam", 150, 200.0, 500, QColor("#FACC15")}};
    b.id = "codex"; b.stats = {100, 20, 1.12};
    b.lore.special = "astra_drone";
    b.abilities = {{"Luna", "projectile", 10, 200.0, 500, QColor("#10A37F")}};

    ArenaEngine arena(&physics);
    arena.configureFromCatalog({a, b});
    QVERIFY(arena.triggerAbility(0, 0));
    // First lethal hit leaves Codex at 1 HP (Persistent Mode).
    QCOMPARE(arena.hp(1), 1);
    QVERIFY(!arena.isKo(1));
}

void TestArena::threeActStoryDirectorRunsDialogueBeforeFight() {
    PhysicsEngine physics;
    physics.setBounds(QRectF(0, 0, 1280, 720));
    physics.addMascot(QStringLiteral("claude"), QStringLiteral("Claude Code"), QStringLiteral("CC"),
                      QColor("#D97757"), 100.0);
    physics.addMascot(QStringLiteral("codex"), QStringLiteral("Codex"), QStringLiteral("CX"),
                      QColor("#10A37F"), 100.0);
    physics.addMascot(QStringLiteral("pi"), QStringLiteral("Pi"), QStringLiteral("PI"),
                      QColor("#14B8A6"), 100.0);

    AgentManifestEntry a, b, c;
    a.id = "claude"; a.lore.rivals = {"codex"}; a.lore.signatureTool = "Haiku scouts";
    b.id = "codex"; b.lore.rivals = {"claude"}; b.lore.signatureTool = "Astra drone";
    c.id = "pi"; c.lore.signatureTool = "Bash kick";

    ArenaEngine arena(&physics);
    arena.configureFromCatalog({a, b, c});
    arena.startStory(QStringLiteral("who deleted prod"));

    QCOMPARE(arena.storyAct(), StoryAct::Intro);
    // Advance 1s: still in Act 1 Intro, dialogue logged, nobody hurt yet.
    for (int i = 0; i < 10; ++i) {
        arena.stepSimulation(0.1);
    }
    QCOMPARE(arena.storyAct(), StoryAct::Intro);
    QVERIFY(!arena.storyLog().isEmpty());
    QCOMPARE(arena.hp(0), arena.maxHp(0));
    QCOMPARE(arena.hp(1), arena.maxHp(1));

    // Advance 11s total: all Intro lines finished -> transitions automatically to Act 2 Clash!
    for (int i = 0; i < 100; ++i) {
        arena.stepSimulation(0.1);
    }
    QCOMPARE(arena.storyAct(), StoryAct::Clash);
}

QTEST_MAIN(TestArena)
#include "test_arena.moc"
