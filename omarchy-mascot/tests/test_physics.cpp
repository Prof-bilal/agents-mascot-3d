#include "PhysicsEngine.h"

#include <QtTest/QtTest>

class TestPhysics : public QObject {
    Q_OBJECT

private slots:
    void dropBouncesHurtsAndSleeps();
    void clampOnResize();
    void dragAndReleaseWakesSimulation();
};

void TestPhysics::dropBouncesHurtsAndSleeps() {
    PhysicsEngine engine;
    engine.setBounds(QRectF(0, 0, 1280, 720));
    engine.addMascot(QStringLiteral("claude"), QStringLiteral("Claude"), QStringLiteral("CC"),
                     QColor("#D97757"), 100.0);

    // Lift mascot near the top and drop it.
    engine.grabMascot(0, 640, 80);
    for (int i = 0; i < 60; ++i) {
        engine.stepSimulation(PhysicsEngine::kFixedDtSec);
    }
    engine.releaseMascot(0);
    QVERIFY(!engine.isSleeping());

    bool sawHurt = false;
    for (int i = 0; i < 400; ++i) {
        engine.stepSimulation(PhysicsEngine::kFixedDtSec);
        if (engine.bodies().at(0).hurtIntensity > 0.0) {
            sawHurt = true;
        }
        if (engine.isSleeping()) {
            break;
        }
    }

    QVERIFY(sawHurt);
    QVERIFY(engine.isSleeping());
    QVERIFY(engine.bodies().at(0).y >= 720.0 - 100.0 - 0.5);
    QCOMPARE(engine.bodies().at(0).vx, 0.0);
    QCOMPARE(engine.bodies().at(0).vy, 0.0);
}

void TestPhysics::clampOnResize() {
    PhysicsEngine engine;
    engine.setBounds(QRectF(0, 0, 1920, 1080));
    engine.addMascot(QStringLiteral("codex"), QStringLiteral("Codex"), QStringLiteral("CX"),
                     QColor("#10A37F"), 100.0);

    engine.setBounds(QRectF(0, 0, 800, 600));
    const MascotBody &b = engine.bodies().at(0);
    QVERIFY(b.x >= 0.0 && b.x + b.size <= 800.0);
    QVERIFY(b.y >= 0.0 && b.y + b.size <= 600.0);
}

void TestPhysics::dragAndReleaseWakesSimulation() {
    PhysicsEngine engine;
    engine.setBounds(QRectF(0, 0, 1280, 720));
    engine.addMascot(QStringLiteral("gemini"), QStringLiteral("Gemini"), QStringLiteral("GM"),
                     QColor("#4E8DF5"), 100.0);
    QVERIFY(engine.isSleeping());

    engine.grabMascot(0, 300, 300);
    QVERIFY(!engine.isSleeping());
    engine.dragMascot(0, 420, 200);
    engine.stepSimulation(PhysicsEngine::kFixedDtSec);
    QVERIFY(engine.bodies().at(0).grabbed);
    engine.releaseMascot(0);
    QVERIFY(!engine.bodies().at(0).grabbed);
}

QTEST_MAIN(TestPhysics)
#include "test_physics.moc"
