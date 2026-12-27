#pragma once

#include "ManifestLoader.h"
#include "PhysicsEngine.h"

#include <QColor>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVector>

struct ArenaProjectile {
    qreal x = 0.0;
    qreal y = 0.0;
    qreal vx = 0.0;
    qreal vy = 0.0;
    int attackerIndex = -1;
    int targetIndex = -1;
    int damage = 14;
    qreal knockback = 320.0;
    qreal lifeMs = 2000.0;
    QColor color;
    QString label;
    QString vfxKind; // "bolt" | "repulsor" | "lightning" | "ring" | "tether"
    bool isBeam = false;
    qreal endX = 0.0;
    qreal endY = 0.0;
};

struct SubAgentEntity {
    int ownerIndex = -1;
    int targetIndex = -1;
    qreal x = 0.0;
    qreal y = 0.0;
    qreal orbitAngle = 0.0;
    qreal lifeMs = 4500.0;
    qreal fireCooldownMs = 900.0;
    QString kind; // "haiku" | "astra_drone" | "bunny"
    QColor color;
};

struct ArenaPopup {
    qreal x = 0.0;
    qreal y = 0.0;
    QString text;
    QColor color;
    qreal lifeMs = 950.0;
};

struct StoryTurn {
    int speakerIndex = -1;
    int targetIndex = -1;
    QString line;
    qreal durationMs = 2300.0;
};

enum class FighterRole {
    Tank,
    Ranger,
    Support,
};

enum class StoryAct {
    None,
    Intro,    // Act 1: dialogue & sides formed (NO fighting yet!)
    Clash,    // Act 2: full-screen fight using unique powers
    Epilogue, // Act 3: closing victory/defeat lines
};

struct FighterState {
    QString id;
    int hp = 100;
    int maxHp = 100;
    int atk = 18;
    qreal spd = 1.15;
    int teamId = 0; // 0 = FFA, 1 = Blue, 2 = Red, 3 = Green
    FighterRole role = FighterRole::Ranger;
    AgentLore lore;
    qreal koTimerMs = 0.0;
    qreal shieldTimerMs = 0.0;
    qreal shieldCooldownMs = 0.0;
    qreal dodgeCooldownMs = 0.0;
    qreal stunTimerMs = 0.0;       // Breakpoint / Lip Gloss freeze
    qreal grilledTimerMs = 0.0;    // /grill or Planner -30% defense mark
    qreal fusionTimerMs = 0.0;     // Devin Fusion Tether (+25% ATK)
    int fusionAllyIndex = -1;
    bool parryReady = false;       // CommandCode 99% Cache Parry
    bool persistentUsed = false;   // Codex survives 1 lethal hit at 1 HP
    int moeCharges = 0;            // Qwen 3-hit charge -> 480B cleave
    qreal thinkCooldownMs = 800.0;
    QVector<qreal> abilityCooldownsMs;
    QVector<AgentAbility> abilities;
};

// 100% local, zero-token arena, unique powers & 3-Act Story Director.
class ArenaEngine : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool arenaActive READ isArenaActive WRITE setArenaActive NOTIFY arenaActiveChanged)
    Q_PROPERTY(bool bossRaidActive READ isBossRaidActive NOTIFY arenaActiveChanged)
    Q_PROPERTY(QString lastQuip READ lastQuip NOTIFY quipChanged)
    Q_PROPERTY(QString storyActName READ storyActName NOTIFY storyChanged)
    Q_PROPERTY(QString storyTopic READ storyTopic NOTIFY storyChanged)
    Q_PROPERTY(QStringList storyLog READ storyLog NOTIFY storyChanged)
    Q_PROPERTY(QVariantList projectiles READ projectilesVariant NOTIFY visualChanged)
    Q_PROPERTY(QVariantList subAgents READ subAgentsVariant NOTIFY visualChanged)
    Q_PROPERTY(QVariantList popups READ popupsVariant NOTIFY visualChanged)
    Q_PROPERTY(int revision READ revision NOTIFY stateChanged)

public:
    static constexpr qreal kKoDurationMs = 10000.0; // 10-second knockdown.
    static constexpr int kTickMs = 33; // ~30 Hz arena logic.

    explicit ArenaEngine(PhysicsEngine *physics, QObject *parent = nullptr);

    void configureFromCatalog(const QVector<AgentManifestEntry> &catalog);

    bool isArenaActive() const { return m_arenaActive; }
    void setArenaActive(bool active);
    bool isBossRaidActive() const { return m_bossIndex >= 0; }
    QString lastQuip() const { return m_lastQuip; }
    QString storyActName() const;
    StoryAct storyAct() const { return m_storyAct; }
    QString storyTopic() const { return m_storyTopic; }
    QStringList storyLog() const { return m_storyLog; }

    int revision() const { return m_revision; }
    QVariantList projectilesVariant() const;
    QVariantList subAgentsVariant() const;
    QVariantList popupsVariant() const;

    Q_INVOKABLE void toggleArena();
    Q_INVOKABLE void splitTwoTeams();
    Q_INVOKABLE void arrangeTeams();
    Q_INVOKABLE void startStory(const QString &topic);
    Q_INVOKABLE void startBossRaid(int bossIndex);
    Q_INVOKABLE void stopBossRaid();
    Q_INVOKABLE void resetAll();
    Q_INVOKABLE void setTeam(int index, int teamId);
    Q_INVOKABLE void cycleTeam(int index);
    Q_INVOKABLE bool triggerAbility(int attackerIndex, int abilityIndex);

    Q_INVOKABLE int hp(int index) const;
    Q_INVOKABLE int maxHp(int index) const;
    Q_INVOKABLE bool isKo(int index) const;
    Q_INVOKABLE bool isShielded(int index) const;
    Q_INVOKABLE bool isStunned(int index) const;
    Q_INVOKABLE bool isGrilled(int index) const;
    Q_INVOKABLE bool isFusionLinked(int index) const;
    Q_INVOKABLE qreal koSecondsLeft(int index) const;
    Q_INVOKABLE int teamId(int index) const;
    Q_INVOKABLE QString specialTag(int index) const;
    Q_INVOKABLE QString originFor(int index) const;
    Q_INVOKABLE QString speechBubbleFor(int index) const;
    Q_INVOKABLE QVariantList abilitiesFor(int index) const;

    // Match memory accessors (exposed for tests).
    int hitCount(int attackerIndex, int targetIndex) const;
    int subAgentCount() const { return static_cast<int>(m_subAgents.size()); }

    // Deterministic step helper exposed for unit testing.
    void stepSimulation(qreal dtSec);

signals:
    void arenaActiveChanged();
    void stateChanged();
    void visualChanged();
    void quipChanged();
    void storyChanged();

private slots:
    void onTick();

private:
    int findBestTarget(int attackerIndex, bool wantAlly) const;
    int findIndexById(const QString &id) const;
    int activeBeamCount() const;
    void applyTacticalSteering(qreal dtSec);
    void applyUniqueSpecial(int attackerIndex, int targetIndex, const AgentAbility &ab);
    void spawnSubAgent(int ownerIndex, const QString &kind, const QColor &color, qreal lifeMs);
    void updateSubAgents(qreal dtSec);
    void updateStoryDirector(qreal dtMs);
    void buildIntroScript(const QString &topic);
    void buildEpilogueScript(int winnerIndex, int loserIndex);
    void logDialogue(int speakerIndex, const QString &line);
    void applyDamage(int attackerIndex, int targetIndex, int damage, qreal dirX, qreal knockback,
                     const QString &label, const QColor &color, bool ignoreShield = false);
    void spawnPopup(qreal x, qreal y, const QString &text, const QColor &color, qreal lifeMs = 950.0);
    void setBubble(int index, const QString &text, qreal durationMs);
    void postQuip(const QString &text);
    void bumpRevision();

    PhysicsEngine *m_physics = nullptr;
    QVector<FighterState> m_fighters;
    QVector<ArenaProjectile> m_projectiles;
    QVector<SubAgentEntity> m_subAgents;
    QVector<ArenaPopup> m_popups;
    QTimer m_timer;
    QElapsedTimer m_elapsed;
    bool m_arenaActive = false;
    int m_revision = 0;
    int m_bossIndex = -1;
    qreal m_baseSize = 96.0;
    QString m_lastQuip;

    // 3-Act Story Director & Deep Argument state.
    StoryAct m_storyAct = StoryAct::None;
    QString m_storyTopic;
    QStringList m_storyLog;
    QVector<StoryTurn> m_scriptQueue;
    qreal m_scriptTimerMs = 0.0;
    int m_leadA = 0;
    int m_leadB = 1;

    // Per-match memory for grounded arguments.
    QHash<QString, int> m_whoHitWhom;
    QHash<QString, QString> m_lastMoveUsed;
    QHash<QString, int> m_whoKoedWhom;
    QHash<QString, int> m_whoSavedWhom;

    QVector<QString> m_bubbleText;
    QVector<qreal> m_bubbleTimerMs;
    int m_quipCounter = 0;
    int m_rouletteCounter = 0;
    // Team combo tracking (1500 ms window for teammate synergy strikes).
    int m_lastHitTeam = 0;
    int m_lastHitAttacker = -1;
    qreal m_lastHitAgeMs = 9999.0;
};
