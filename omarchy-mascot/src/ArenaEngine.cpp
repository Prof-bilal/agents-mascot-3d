#include "ArenaEngine.h"

#include <QVariantMap>
#include <QtMath>
#include <algorithm>
#include <cmath>

ArenaEngine::ArenaEngine(PhysicsEngine *physics, QObject *parent)
    : QObject(parent), m_physics(physics) {
    m_timer.setInterval(kTickMs);
    connect(&m_timer, &QTimer::timeout, this, &ArenaEngine::onTick);
}

void ArenaEngine::configureFromCatalog(const QVector<AgentManifestEntry> &catalog) {
    m_fighters.clear();
    m_projectiles.clear();
    m_subAgents.clear();
    m_popups.clear();
    m_bubbleText.clear();
    m_bubbleTimerMs.clear();
    m_whoHitWhom.clear();
    m_lastMoveUsed.clear();
    m_whoKoedWhom.clear();
    m_whoSavedWhom.clear();
    m_scriptQueue.clear();
    m_storyAct = StoryAct::None;

    if (!m_physics) {
        return;
    }

    const auto &bodies = m_physics->bodies();
    if (!bodies.isEmpty()) {
        m_baseSize = bodies[0].size;
    }
    m_bubbleText.resize(bodies.size());
    m_bubbleTimerMs.fill(0.0, bodies.size());

    for (int i = 0; i < bodies.size(); ++i) {
        FighterState f;
        f.id = bodies[i].id;
        for (const AgentManifestEntry &e : catalog) {
            if (e.id == f.id) {
                f.maxHp = e.stats.maxHp;
                f.hp = e.stats.maxHp;
                f.atk = e.stats.atk;
                f.spd = e.stats.spd;
                f.lore = e.lore;
                f.abilities = e.abilities;
                break;
            }
        }
        if (f.abilities.isEmpty()) {
            f.abilities.append({QStringLiteral("Strike"), QStringLiteral("dash"), f.atk, 320.0,
                                1800, bodies[i].accentColor});
        }
        bool hasHeal = false;
        for (const AgentAbility &ab : f.abilities) {
            if (ab.kind == QLatin1String("heal")) {
                hasHeal = true;
                break;
            }
        }
        if (hasHeal) {
            f.role = FighterRole::Support;
        } else if (f.maxHp >= 110) {
            f.role = FighterRole::Tank;
        } else {
            f.role = FighterRole::Ranger;
        }
        f.abilityCooldownsMs.fill(0.0, f.abilities.size());
        f.thinkCooldownMs = 450.0 + (i % 4) * 260.0;
        m_fighters.append(f);
    }
    bumpRevision();
    emit visualChanged();
    emit storyChanged();
}

QString ArenaEngine::storyActName() const {
    switch (m_storyAct) {
    case StoryAct::Intro:
        return QStringLiteral("Act 1: Argument");
    case StoryAct::Clash:
        return QStringLiteral("Act 2: Clash");
    case StoryAct::Epilogue:
        return QStringLiteral("Act 3: Epilogue");
    default:
        return QStringLiteral("Peaceful");
    }
}

void ArenaEngine::setArenaActive(bool active) {
    if (m_arenaActive == active) {
        return;
    }
    m_arenaActive = active;
    if (m_arenaActive) {
        if (m_physics) {
            m_physics->setGravityScale(0.18);
        }
        if (m_storyAct == StoryAct::None) {
            m_storyAct = StoryAct::Clash;
            emit storyChanged();
        }
        m_elapsed.start();
        m_timer.start();
    } else {
        m_timer.stop();
        m_projectiles.clear();
        m_subAgents.clear();
        m_popups.clear();
        if (m_physics) {
            m_physics->setGravityScale(1.0);
        }
        m_storyAct = StoryAct::None;
        emit storyChanged();
        emit visualChanged();
    }
    emit arenaActiveChanged();
    bumpRevision();
}

void ArenaEngine::toggleArena() {
    const bool next = !m_arenaActive;
    if (next) {
        m_storyTopic.clear();
    }
    setArenaActive(next);
    if (next) {
        arrangeTeams();
    }
}

void ArenaEngine::splitTwoTeams() {
    for (int i = 0; i < m_fighters.size(); ++i) {
        m_fighters[i].teamId = (i % 2 == 0) ? 1 : 2;
        m_fighters[i].hp = m_fighters[i].maxHp;
        m_fighters[i].koTimerMs = 0.0;
        m_fighters[i].shieldTimerMs = 0.0;
        m_fighters[i].stunTimerMs = 0.0;
        m_fighters[i].grilledTimerMs = 0.0;
        m_fighters[i].persistentUsed = false;
    }
    arrangeTeams();
    postQuip(QStringLiteral("Team 1 (Left) vs Team 2 (Right) — FIGHT!"));
    m_storyTopic.clear();
    m_storyAct = StoryAct::Clash;
    setArenaActive(true);
    emit storyChanged();
    bumpRevision();
}

void ArenaEngine::arrangeTeams() {
    if (!m_physics || m_fighters.isEmpty()) {
        return;
    }
    const QRectF bounds = m_physics->bounds();
    const qreal w = std::max(400.0, bounds.width());
    const qreal h = std::max(300.0, bounds.height());
    const auto &bodies = m_physics->bodies();

    QVector<int> team1, team2, others;
    for (int i = 0; i < m_fighters.size(); ++i) {
        if (m_fighters[i].teamId == 1) {
            team1.append(i);
        } else if (m_fighters[i].teamId == 2) {
            team2.append(i);
        } else {
            others.append(i);
        }
    }

    auto placeGroup = [&](const QVector<int> &group, qreal minX, qreal maxX) {
        if (group.isEmpty()) {
            return;
        }
        const int n = static_cast<int>(group.size());
        for (int k = 0; k < n; ++k) {
            const int idx = group[k];
            const qreal sz = bodies[idx].size;
            const qreal t = (n == 1) ? 0.5 : static_cast<qreal>(k) / (n - 1);
            const qreal x = minX + (maxX - minX - sz) * t;
            const qreal laneY = h * (0.24 + 0.52 * ((k % 3) / 2.0)) - sz * 0.5;
            m_physics->moveBodyTo(idx, x, laneY);
        }
    };

    if (!team1.isEmpty() && !team2.isEmpty()) {
        placeGroup(team1, 48.0, w * 0.36);
        placeGroup(team2, w * 0.64, w - 48.0);
        placeGroup(others, w * 0.40, w * 0.60);
    } else {
        const int n = static_cast<int>(m_fighters.size());
        for (int i = 0; i < n; ++i) {
            const qreal sz = bodies[i].size;
            const qreal t = (n == 1) ? 0.5 : static_cast<qreal>(i) / (n - 1);
            const qreal x = 48.0 + (w - 96.0 - sz) * t;
            const qreal laneY = h * (0.26 + 0.50 * ((i % 3) / 2.0)) - sz * 0.5;
            m_physics->moveBodyTo(i, x, laneY);
        }
    }
}

void ArenaEngine::startStory(const QString &topic) {
    if (m_fighters.size() < 2) {
        return;
    }
    const QString cleaned = topic.trimmed().isEmpty() ? QStringLiteral("who broke production")
                                                      : topic.trimmed().left(80);
    m_storyTopic = cleaned;
    m_storyLog.clear();
    m_scriptQueue.clear();
    m_subAgents.clear();
    m_projectiles.clear();
    m_whoHitWhom.clear();
    m_lastMoveUsed.clear();
    m_whoKoedWhom.clear();
    m_whoSavedWhom.clear();
    m_bubbleText.fill(QString());
    m_bubbleTimerMs.fill(0.0);

    // Pick two lead rivals using the lore rival graph when possible.
    m_leadA = 0;
    m_leadB = 1;
    for (const QString &rid : m_fighters[0].lore.rivals) {
        const int found = findIndexById(rid);
        if (found >= 0 && found != m_leadA) {
            m_leadB = found;
            break;
        }
    }

    // Auto-form sides from allies/rivals lore graph.
    for (int i = 0; i < m_fighters.size(); ++i) {
        FighterState &f = m_fighters[i];
        f.hp = f.maxHp;
        f.koTimerMs = 0.0;
        f.shieldTimerMs = 0.0;
        f.stunTimerMs = 0.0;
        f.grilledTimerMs = 0.0;
        f.fusionTimerMs = 0.0;
        f.persistentUsed = false;
        f.moeCharges = 0;
        if (i == m_leadA) {
            f.teamId = 1;
        } else if (i == m_leadB) {
            f.teamId = 2;
        } else if (f.lore.allies.contains(m_fighters[m_leadA].id)) {
            f.teamId = 1;
        } else if (f.lore.allies.contains(m_fighters[m_leadB].id)) {
            f.teamId = 2;
        } else {
            f.teamId = (i % 2 == 0) ? 1 : 2;
        }
    }

    arrangeTeams();
    buildIntroScript(cleaned);
    m_storyAct = StoryAct::Intro;
    m_scriptTimerMs = 0.0;
    m_arenaActive = true;
    if (m_physics) {
        m_physics->setGravityScale(0.18);
    }
    m_elapsed.start();
    m_timer.start();
    postQuip(QStringLiteral("Act 1 — \"%1\"").arg(cleaned));
    emit arenaActiveChanged();
    emit storyChanged();
    bumpRevision();
}

void ArenaEngine::buildIntroScript(const QString &topic) {
    const auto &bodies = m_physics->bodies();
    const QString aName = bodies[m_leadA].name.section(QLatin1Char(' '), 0, 0);
    const QString bName = bodies[m_leadB].name.section(QLatin1Char(' '), 0, 0);
    const QString aTool = m_fighters[m_leadA].lore.signatureTool;
    const QString bTool = m_fighters[m_leadB].lore.signatureTool;

    m_scriptQueue.append(
        {m_leadA, m_leadB,
         QStringLiteral("I traced \"%1\"—everything points to %2.").arg(topic, bName), 2100.0});
    m_scriptQueue.append(
        {m_leadB, m_leadA,
         QStringLiteral("Why you do this, %1?! My %2 was clean!").arg(aName, bTool), 2200.0});
    m_scriptQueue.append(
        {m_leadA, m_leadB,
         QStringLiteral("Check the diff, %1. My %2 never lies.").arg(bName, aTool), 2100.0});

    // Third-party interruption from another fighter if available.
    if (m_fighters.size() >= 3) {
        const int third = (m_leadA != 2 && m_leadB != 2) ? 2 : (m_fighters.size() - 1);
        const QString tTool = m_fighters[third].lore.signatureTool;
        m_scriptQueue.append(
            {third, m_leadB,
             QStringLiteral("Enough talk—let me settle \"%1\" with my %2!").arg(topic, tTool),
             2100.0});
    }

    m_scriptQueue.append(
        {m_leadB, m_leadA, QStringLiteral("Fine. Teams up—show me your strongest move!"), 1800.0});
}

void ArenaEngine::buildEpilogueScript(int winnerIndex, int loserIndex) {
    if (winnerIndex < 0 || loserIndex < 0 || !m_physics) {
        return;
    }
    const auto &bodies = m_physics->bodies();
    const QString wName = bodies[winnerIndex].name.section(QLatin1Char(' '), 0, 0);
    const QString lName = bodies[loserIndex].name.section(QLatin1Char(' '), 0, 0);
    const QString topic = m_storyTopic.isEmpty() ? QStringLiteral("this match") : m_storyTopic;

    m_scriptQueue.clear();
    m_scriptQueue.append(
        {winnerIndex, loserIndex,
         QStringLiteral("Case closed on \"%1\", %2.").arg(topic, lName), 2400.0});
    m_scriptQueue.append(
        {loserIndex, winnerIndex,
         QStringLiteral("10s… next time %1 wins, %2!").arg(lName, wName), 2400.0});
    m_scriptTimerMs = 0.0;
    m_storyAct = StoryAct::Epilogue;
    emit storyChanged();
}

void ArenaEngine::logDialogue(int speakerIndex, const QString &line) {
    if (!m_physics || speakerIndex < 0 || speakerIndex >= m_physics->bodies().size()) {
        return;
    }
    const QString name = m_physics->bodies()[speakerIndex].name.section(QLatin1Char(' '), 0, 0);
    const QString entry = QStringLiteral("%1: %2").arg(name, line);
    m_storyLog.append(entry);
    if (m_storyLog.size() > 60) {
        m_storyLog.removeFirst();
    }
    emit storyChanged();
}

void ArenaEngine::updateStoryDirector(qreal dtMs) {
    if (m_storyAct == StoryAct::Intro) {
        m_scriptTimerMs -= dtMs;
        if (m_scriptTimerMs <= 0.0) {
            if (!m_scriptQueue.isEmpty()) {
                const StoryTurn turn = m_scriptQueue.takeFirst();
                setBubble(turn.speakerIndex, turn.line, turn.durationMs + 300.0);
                logDialogue(turn.speakerIndex, turn.line);
                postQuip(turn.line);
                m_scriptTimerMs = turn.durationMs;
                bumpRevision();
            } else {
                // Transition from Act 1 dialogue -> Act 2 Clash!
                m_storyAct = StoryAct::Clash;
                postQuip(QStringLiteral("ACT 2: CLASH BEGINS!"));
                emit storyChanged();
                bumpRevision();
            }
        }
    } else if (m_storyAct == StoryAct::Epilogue) {
        m_scriptTimerMs -= dtMs;
        if (m_scriptTimerMs <= 0.0 && !m_scriptQueue.isEmpty()) {
            const StoryTurn turn = m_scriptQueue.takeFirst();
            setBubble(turn.speakerIndex, turn.line, turn.durationMs + 400.0);
            logDialogue(turn.speakerIndex, turn.line);
            postQuip(turn.line);
            m_scriptTimerMs = turn.durationMs;
            bumpRevision();
        }
    }
}

void ArenaEngine::startBossRaid(int bossIndex) {
    if (!m_physics || bossIndex < 0 || bossIndex >= m_fighters.size()) {
        return;
    }
    stopBossRaid();
    m_bossIndex = bossIndex;
    for (int i = 0; i < m_fighters.size(); ++i) {
        FighterState &f = m_fighters[i];
        f.koTimerMs = 0.0;
        f.stunTimerMs = 0.0;
        f.grilledTimerMs = 0.0;
        f.persistentUsed = false;
        f.abilityCooldownsMs.fill(0.0, f.abilities.size());
        if (i == bossIndex) {
            f.maxHp = 300;
            f.hp = 300;
            f.teamId = 2;
            m_physics->setMascotSize(i, std::min(180.0, m_baseSize * 1.75));
        } else {
            f.hp = f.maxHp;
            f.teamId = 1;
            m_physics->setMascotSize(i, m_baseSize);
        }
    }
    arrangeTeams();
    m_storyAct = StoryAct::Clash;
    postQuip(QStringLiteral("BOSS RAID: %1 (300 HP) vs Team 1!")
                 .arg(m_physics->bodies()[bossIndex].name));
    setArenaActive(true);
    emit storyChanged();
    bumpRevision();
}

void ArenaEngine::stopBossRaid() {
    if (m_bossIndex < 0 || !m_physics) {
        return;
    }
    for (int i = 0; i < m_fighters.size(); ++i) {
        m_physics->setMascotSize(i, m_baseSize);
        m_fighters[i].hp = m_fighters[i].maxHp;
        m_fighters[i].koTimerMs = 0.0;
        m_fighters[i].teamId = 0;
    }
    m_bossIndex = -1;
    emit arenaActiveChanged();
    bumpRevision();
}

void ArenaEngine::resetAll() {
    for (FighterState &f : m_fighters) {
        f.hp = f.maxHp;
        f.koTimerMs = 0.0;
        f.shieldTimerMs = 0.0;
        f.stunTimerMs = 0.0;
        f.grilledTimerMs = 0.0;
        f.fusionTimerMs = 0.0;
        f.persistentUsed = false;
        f.moeCharges = 0;
        f.abilityCooldownsMs.fill(0.0, f.abilities.size());
    }
    m_projectiles.clear();
    m_subAgents.clear();
    m_popups.clear();
    m_scriptQueue.clear();
    m_storyAct = m_arenaActive ? StoryAct::Clash : StoryAct::None;
    bumpRevision();
    emit storyChanged();
    emit visualChanged();
}

void ArenaEngine::setTeam(int index, int teamId) {
    if (index < 0 || index >= m_fighters.size()) {
        return;
    }
    const int oldTeam = m_fighters[index].teamId;
    const int nextTeam = std::clamp(teamId, 0, 3);
    m_fighters[index].teamId = nextTeam;
    if (oldTeam != 0 && nextTeam != oldTeam && m_physics) {
        const QString line = QStringLiteral("Switching sides—don't follow me!");
        setBubble(index, line, 2000.0);
        logDialogue(index, line);
    }
    bumpRevision();
}

void ArenaEngine::cycleTeam(int index) {
    if (index < 0 || index >= m_fighters.size()) {
        return;
    }
    setTeam(index, (m_fighters[index].teamId + 1) % 4);
}

int ArenaEngine::hp(int index) const {
    return (index >= 0 && index < m_fighters.size()) ? m_fighters[index].hp : 0;
}

int ArenaEngine::maxHp(int index) const {
    return (index >= 0 && index < m_fighters.size()) ? m_fighters[index].maxHp : 100;
}

bool ArenaEngine::isKo(int index) const {
    return (index >= 0 && index < m_fighters.size()) && m_fighters[index].koTimerMs > 0.0;
}

bool ArenaEngine::isShielded(int index) const {
    return (index >= 0 && index < m_fighters.size()) && m_fighters[index].shieldTimerMs > 0.0;
}

bool ArenaEngine::isStunned(int index) const {
    return (index >= 0 && index < m_fighters.size()) && m_fighters[index].stunTimerMs > 0.0;
}

bool ArenaEngine::isGrilled(int index) const {
    return (index >= 0 && index < m_fighters.size()) && m_fighters[index].grilledTimerMs > 0.0;
}

bool ArenaEngine::isFusionLinked(int index) const {
    return (index >= 0 && index < m_fighters.size()) && m_fighters[index].fusionTimerMs > 0.0;
}

qreal ArenaEngine::koSecondsLeft(int index) const {
    if (index < 0 || index >= m_fighters.size() || m_fighters[index].koTimerMs <= 0.0) {
        return 0.0;
    }
    return m_fighters[index].koTimerMs / 1000.0;
}

int ArenaEngine::teamId(int index) const {
    return (index >= 0 && index < m_fighters.size()) ? m_fighters[index].teamId : 0;
}

QString ArenaEngine::specialTag(int index) const {
    return (index >= 0 && index < m_fighters.size()) ? m_fighters[index].lore.special : QString();
}

QString ArenaEngine::originFor(int index) const {
    return (index >= 0 && index < m_fighters.size()) ? m_fighters[index].lore.origin : QString();
}

QString ArenaEngine::speechBubbleFor(int index) const {
    if (index < 0 || index >= m_bubbleTimerMs.size() || m_bubbleTimerMs[index] <= 0.0) {
        return {};
    }
    return m_bubbleText[index];
}

int ArenaEngine::hitCount(int attackerIndex, int targetIndex) const {
    if (attackerIndex < 0 || attackerIndex >= m_fighters.size() || targetIndex < 0 ||
        targetIndex >= m_fighters.size()) {
        return 0;
    }
    return m_whoHitWhom.value(m_fighters[attackerIndex].id + QLatin1Char('>') +
                              m_fighters[targetIndex].id);
}

QVariantList ArenaEngine::abilitiesFor(int index) const {
    QVariantList out;
    if (index < 0 || index >= m_fighters.size()) {
        return out;
    }
    const FighterState &f = m_fighters[index];
    for (int i = 0; i < f.abilities.size(); ++i) {
        const AgentAbility &ab = f.abilities[i];
        QVariantMap m;
        m.insert(QStringLiteral("index"), i);
        m.insert(QStringLiteral("name"), ab.name);
        m.insert(QStringLiteral("kind"), ab.kind);
        m.insert(QStringLiteral("damage"), ab.damage);
        m.insert(QStringLiteral("color"), ab.color);
        m.insert(QStringLiteral("ready"),
                 i < f.abilityCooldownsMs.size() ? f.abilityCooldownsMs[i] <= 0.0 : true);
        out.append(m);
    }
    return out;
}

QVariantList ArenaEngine::projectilesVariant() const {
    QVariantList out;
    out.reserve(m_projectiles.size());
    for (const ArenaProjectile &p : m_projectiles) {
        QVariantMap m;
        m.insert(QStringLiteral("x"), p.x);
        m.insert(QStringLiteral("y"), p.y);
        m.insert(QStringLiteral("endX"), p.endX);
        m.insert(QStringLiteral("endY"), p.endY);
        m.insert(QStringLiteral("isBeam"), p.isBeam);
        m.insert(QStringLiteral("vfxKind"), p.vfxKind);
        m.insert(QStringLiteral("color"), p.color);
        out.append(m);
    }
    return out;
}

QVariantList ArenaEngine::subAgentsVariant() const {
    QVariantList out;
    out.reserve(m_subAgents.size());
    for (const SubAgentEntity &s : m_subAgents) {
        QVariantMap m;
        m.insert(QStringLiteral("x"), s.x);
        m.insert(QStringLiteral("y"), s.y);
        m.insert(QStringLiteral("kind"), s.kind);
        m.insert(QStringLiteral("color"), s.color);
        out.append(m);
    }
    return out;
}

QVariantList ArenaEngine::popupsVariant() const {
    QVariantList out;
    out.reserve(m_popups.size());
    for (const ArenaPopup &p : m_popups) {
        QVariantMap m;
        m.insert(QStringLiteral("x"), p.x);
        m.insert(QStringLiteral("y"), p.y);
        m.insert(QStringLiteral("text"), p.text);
        m.insert(QStringLiteral("color"), p.color);
        m.insert(QStringLiteral("opacity"), std::clamp(p.lifeMs / 400.0, 0.0, 1.0));
        out.append(m);
    }
    return out;
}

int ArenaEngine::findIndexById(const QString &id) const {
    for (int i = 0; i < m_fighters.size(); ++i) {
        if (m_fighters[i].id == id) {
            return i;
        }
    }
    return -1;
}

int ArenaEngine::findBestTarget(int attackerIndex, bool wantAlly) const {
    if (!m_physics || attackerIndex < 0 || attackerIndex >= m_fighters.size()) {
        return -1;
    }
    const auto &bodies = m_physics->bodies();
    const FighterState &atk = m_fighters[attackerIndex];

    int best = -1;
    qreal bestScore = 1e12;
    for (int i = 0; i < m_fighters.size(); ++i) {
        if (m_fighters[i].koTimerMs > 0.0) {
            continue;
        }
        const bool sameTeam = (atk.teamId != 0 && m_fighters[i].teamId == atk.teamId);
        if (wantAlly) {
            if (!sameTeam && i != attackerIndex) {
                continue;
            }
            if (m_fighters[i].hp >= m_fighters[i].maxHp) {
                continue;
            }
            if (m_fighters[i].hp < bestScore) {
                bestScore = m_fighters[i].hp;
                best = i;
            }
        } else {
            if (i == attackerIndex || sameTeam) {
                continue;
            }
            const qreal dx = bodies[i].x - bodies[attackerIndex].x;
            const qreal dy = bodies[i].y - bodies[attackerIndex].y;
            const qreal dist = qHypot(dx, dy);
            if (dist < bestScore) {
                bestScore = dist;
                best = i;
            }
        }
    }
    return best;
}

int ArenaEngine::activeBeamCount() const {
    int c = 0;
    for (const ArenaProjectile &p : m_projectiles) {
        if (p.isBeam) {
            ++c;
        }
    }
    return c;
}

void ArenaEngine::setBubble(int index, const QString &text, qreal durationMs) {
    if (index < 0 || index >= m_bubbleTimerMs.size()) {
        return;
    }
    int visibleCount = 0;
    int oldestIdx = -1;
    qreal minRemaining = 1e9;
    for (int i = 0; i < m_bubbleTimerMs.size(); ++i) {
        if (m_bubbleTimerMs[i] > 0.0) {
            ++visibleCount;
            if (i != index && m_bubbleTimerMs[i] < minRemaining) {
                minRemaining = m_bubbleTimerMs[i];
                oldestIdx = i;
            }
        }
    }
    if (visibleCount >= 2 && m_bubbleTimerMs[index] <= 0.0 && oldestIdx >= 0) {
        m_bubbleTimerMs[oldestIdx] = 0.0;
        m_bubbleText[oldestIdx].clear();
    }
    m_bubbleText[index] = text;
    m_bubbleTimerMs[index] = durationMs;
}

void ArenaEngine::postQuip(const QString &text) {
    if (m_lastQuip != text) {
        m_lastQuip = text;
        emit quipChanged();
    }
}

void ArenaEngine::spawnSubAgent(int ownerIndex, const QString &kind, const QColor &color,
                                qreal lifeMs) {
    if (!m_physics || ownerIndex < 0 || ownerIndex >= m_physics->bodies().size()) {
        return;
    }
    if (m_subAgents.size() >= 10) {
        return;
    }
    const auto &b = m_physics->bodies()[ownerIndex];
    SubAgentEntity s;
    s.ownerIndex = ownerIndex;
    s.kind = kind;
    s.color = color;
    s.lifeMs = lifeMs;
    s.orbitAngle = static_cast<qreal>(m_subAgents.size()) * 1.9;
    s.x = b.x + b.size * 0.5;
    s.y = b.y + b.size * 0.5;
    m_subAgents.append(s);
}

void ArenaEngine::applyUniqueSpecial(int attackerIndex, int targetIndex, const AgentAbility &ab) {
    FighterState &atk = m_fighters[attackerIndex];
    const auto &bodies = m_physics->bodies();
    const qreal ax = bodies[attackerIndex].x + bodies[attackerIndex].size * 0.5;
    const qreal ay = bodies[attackerIndex].y + bodies[attackerIndex].size * 0.5;
    const QString &sp = atk.lore.special;

    if (sp == QLatin1String("summon_haiku") && ab.kind == QLatin1String("dash")) {
        spawnSubAgent(attackerIndex, QStringLiteral("haiku"), QColor("#D97757"), 4500.0);
        spawnSubAgent(attackerIndex, QStringLiteral("haiku"), QColor("#F59E0B"), 4500.0);
        spawnPopup(ax, ay - 30, QStringLiteral("+2 Haiku Scouts!"), QColor("#F59E0B"), 950.0);
    } else if (sp == QLatin1String("astra_drone") && ab.kind == QLatin1String("beam")) {
        spawnSubAgent(attackerIndex, QStringLiteral("astra_drone"), QColor("#10A37F"), 5500.0);
        spawnPopup(ax, ay - 30, QStringLiteral("Astra Drone Online!"), QColor("#38BDF8"), 1000.0);
    } else if (sp == QLatin1String("bunny") && ab.kind == QLatin1String("heal")) {
        spawnSubAgent(attackerIndex, QStringLiteral("bunny"), QColor("#10B981"), 5000.0);
        spawnPopup(ax, ay - 30, QStringLiteral("Bunny Coordinator!"), QColor("#10B981"), 950.0);
    } else if (sp == QLatin1String("swarm") && targetIndex >= 0) {
        // Fan out 4 extra swarm bolts across the screen.
        for (int k = 0; k < 4; ++k) {
            ArenaProjectile p;
            p.x = ax;
            p.y = ay;
            p.vx = ((k % 2 == 0) ? 1.0 : -1.0) * (320.0 + k * 90.0);
            p.vy = -220.0 + k * 90.0;
            p.attackerIndex = attackerIndex;
            p.targetIndex = targetIndex;
            p.damage = 5;
            p.knockback = 120.0;
            p.lifeMs = 1500.0;
            p.color = QColor("#3B82F6");
            p.label = QStringLiteral("Swarm");
            m_projectiles.append(p);
        }
    } else if (sp == QLatin1String("freeze") && targetIndex >= 0) {
        m_fighters[targetIndex].stunTimerMs = 1500.0;
        spawnPopup(bodies[targetIndex].x + bodies[targetIndex].size * 0.5,
                   bodies[targetIndex].y - 24, QStringLiteral("PAUSED! 1.5s"),
                   QColor("#67E8F9"), 1000.0);
    } else if (sp == QLatin1String("stun") && targetIndex >= 0) {
        m_fighters[targetIndex].stunTimerMs = 1200.0;
        spawnPopup(bodies[targetIndex].x + bodies[targetIndex].size * 0.5,
                   bodies[targetIndex].y - 24, QStringLiteral("STUN!"),
                   QColor("#F472B6"), 900.0);
    } else if (sp == QLatin1String("grill") && targetIndex >= 0) {
        m_fighters[targetIndex].grilledTimerMs = 5000.0;
        spawnPopup(bodies[targetIndex].x + bodies[targetIndex].size * 0.5,
                   bodies[targetIndex].y - 24, QStringLiteral("GRILLED! -30% DEF"),
                   QColor("#A3E635"), 1000.0);
    } else if (sp == QLatin1String("parry")) {
        atk.parryReady = true;
    } else if (sp == QLatin1String("fusion")) {
        // Link to strongest living teammate.
        int bestAlly = -1;
        for (int i = 0; i < m_fighters.size(); ++i) {
            if (i != attackerIndex && m_fighters[i].koTimerMs <= 0.0 && atk.teamId != 0 &&
                m_fighters[i].teamId == atk.teamId) {
                bestAlly = i;
                break;
            }
        }
        if (bestAlly >= 0) {
            atk.fusionTimerMs = 5000.0;
            atk.fusionAllyIndex = bestAlly;
            m_fighters[bestAlly].fusionTimerMs = 5000.0;
            m_fighters[bestAlly].fusionAllyIndex = attackerIndex;
            spawnPopup(ax, ay - 26, QStringLiteral("FUSION LINK! +25% ATK"),
                       QColor("#22C55E"), 1100.0);
        }
    } else if (sp == QLatin1String("moe_charge")) {
        atk.moeCharges++;
        if (atk.moeCharges >= 3 && targetIndex >= 0) {
            atk.moeCharges = 0;
            spawnPopup(ax, ay - 26, QStringLiteral("480B OVERDRIVE!"), QColor("#818CF8"), 1000.0);
            applyDamage(attackerIndex, targetIndex, 16, 1.0, 420.0,
                        QStringLiteral("480B Cleave"), QColor("#4F46E5"), true);
        }
    } else if (sp == QLatin1String("roulette") && targetIndex >= 0) {
        const int r = (m_rouletteCounter++) % 3;
        if (r == 0) {
            m_fighters[targetIndex].stunTimerMs = 1000.0;
            spawnPopup(ax, ay - 24, QStringLiteral("ROULETTE: ICE!"), QColor("#38BDF8"), 900.0);
        } else if (r == 1) {
            atk.hp = std::min(atk.maxHp, atk.hp + 10);
            spawnPopup(ax, ay - 24, QStringLiteral("ROULETTE: +10 HP!"), QColor("#22C55E"), 900.0);
        } else {
            m_fighters[targetIndex].grilledTimerMs = 3000.0;
            spawnPopup(ax, ay - 24, QStringLiteral("ROULETTE: SHRED!"), QColor("#F97316"), 900.0);
        }
    }
}

void ArenaEngine::updateSubAgents(qreal dtSec) {
    if (!m_physics) {
        return;
    }
    const qreal dtMs = dtSec * 1000.0;
    const auto &bodies = m_physics->bodies();
    for (int i = m_subAgents.size() - 1; i >= 0; --i) {
        SubAgentEntity &s = m_subAgents[i];
        s.lifeMs -= dtMs;
        if (s.lifeMs <= 0.0 || s.ownerIndex < 0 || s.ownerIndex >= bodies.size() ||
            m_fighters[s.ownerIndex].koTimerMs > 0.0) {
            m_subAgents.removeAt(i);
            continue;
        }
        const MascotBody &ob = bodies[s.ownerIndex];
        s.orbitAngle += dtSec * 3.4;
        const qreal r = ob.size * 0.72;
        s.x = ob.x + ob.size * 0.5 + std::cos(s.orbitAngle) * r;
        s.y = ob.y + ob.size * 0.5 + std::sin(s.orbitAngle) * r * 0.6;

        s.fireCooldownMs -= dtMs;
        if (s.fireCooldownMs <= 0.0) {
            s.fireCooldownMs = 1100.0;
            if (s.kind == QLatin1String("bunny")) {
                const int ally = findBestTarget(s.ownerIndex, true);
                if (ally >= 0) {
                    m_fighters[ally].hp = std::min(m_fighters[ally].maxHp, m_fighters[ally].hp + 6);
                    spawnPopup(s.x, s.y - 10, QStringLiteral("Bunny +6"), QColor("#10B981"), 650.0);
                }
            } else {
                const int target = findBestTarget(s.ownerIndex, false);
                if (target >= 0) {
                    ArenaProjectile bolt;
                    bolt.x = s.x;
                    bolt.y = s.y;
                    const qreal tx = bodies[target].x + bodies[target].size * 0.5;
                    const qreal ty = bodies[target].y + bodies[target].size * 0.5;
                    const qreal dist = std::max(1.0, qHypot(tx - s.x, ty - s.y));
                    bolt.vx = ((tx - s.x) / dist) * 580.0;
                    bolt.vy = ((ty - s.y) / dist) * 580.0;
                    bolt.attackerIndex = s.ownerIndex;
                    bolt.targetIndex = target;
                    bolt.damage = (s.kind == QLatin1String("astra_drone")) ? 8 : 5;
                    bolt.knockback = 140.0;
                    bolt.lifeMs = 1400.0;
                    bolt.color = s.color;
                    bolt.label = (s.kind == QLatin1String("astra_drone")) ? QStringLiteral("Astra")
                                                                          : QStringLiteral("Haiku");
                    m_projectiles.append(bolt);
                }
            }
        }
    }
}

bool ArenaEngine::triggerAbility(int attackerIndex, int abilityIndex) {
    if (!m_physics || attackerIndex < 0 || attackerIndex >= m_fighters.size()) {
        return false;
    }
    FighterState &atk = m_fighters[attackerIndex];
    if (atk.koTimerMs > 0.0 || atk.stunTimerMs > 0.0 || abilityIndex < 0 ||
        abilityIndex >= atk.abilities.size()) {
        return false;
    }
    if (atk.abilityCooldownsMs[abilityIndex] > 0.0) {
        return false;
    }

    const AgentAbility &ab = atk.abilities[abilityIndex];
    const auto &bodies = m_physics->bodies();
    const MascotBody &aBody = bodies[attackerIndex];
    const qreal ax = aBody.x + aBody.size * 0.5;
    const qreal ay = aBody.y + aBody.size * 0.5;

    if (ab.kind == QLatin1String("heal")) {
        const int ally = findBestTarget(attackerIndex, true);
        if (ally < 0) {
            return false;
        }
        FighterState &t = m_fighters[ally];
        const int healed = std::min(ab.damage, t.maxHp - t.hp);
        t.hp += healed;
        atk.abilityCooldownsMs[abilityIndex] = ab.cooldownMs;
        m_whoSavedWhom[atk.id + QLatin1Char('>') + t.id]++;
        spawnPopup(bodies[ally].x + bodies[ally].size * 0.5, bodies[ally].y - 12,
                   QStringLiteral("%1 +%2").arg(ab.name).arg(healed), QColor("#22C55E"));
        applyUniqueSpecial(attackerIndex, ally, ab);
        bumpRevision();
        emit visualChanged();
        return true;
    }

    const int target = findBestTarget(attackerIndex, false);
    if (target < 0) {
        return false;
    }
    const MascotBody &tBody = bodies[target];
    const qreal tx = tBody.x + tBody.size * 0.5;
    const qreal ty = tBody.y + tBody.size * 0.5;
    const qreal dx = tx - ax;
    const qreal dy = ty - ay;
    const qreal dist = std::max(1.0, qHypot(dx, dy));
    const qreal dirX = dx / dist;

    if (ab.kind == QLatin1String("beam")) {
        if (activeBeamCount() >= 2) {
            return false;
        }
        atk.abilityCooldownsMs[abilityIndex] = ab.cooldownMs;
        const bool isElectric = (ab.color.hue() >= 160 && ab.color.hue() <= 300) ||
                                ab.name.contains(QLatin1String("Astra"), Qt::CaseInsensitive) ||
                                ab.name.contains(QLatin1String("Carbon"), Qt::CaseInsensitive);
        ArenaProjectile beam;
        beam.x = ax;
        beam.y = ay;
        beam.endX = tx;
        beam.endY = ty;
        beam.isBeam = true;
        beam.vfxKind = isElectric ? QStringLiteral("lightning") : QStringLiteral("repulsor");
        beam.lifeMs = isElectric ? 420.0 : 340.0;
        beam.color = ab.color;
        m_projectiles.append(beam);
        applyDamage(attackerIndex, target, ab.damage, dirX, ab.knockback, ab.name, ab.color,
                    atk.lore.special == QLatin1String("shield_break"));
    } else if (ab.kind == QLatin1String("dash") || ab.kind == QLatin1String("slam")) {
        atk.abilityCooldownsMs[abilityIndex] = ab.cooldownMs;
        m_physics->applyImpulse(attackerIndex, dirX * (ab.kind == "slam" ? 260.0 : 420.0),
                                ab.kind == "slam" ? -340.0 : -140.0);
        if (ab.kind == QLatin1String("slam")) {
            ArenaProjectile ring;
            ring.x = tx;
            ring.y = ty + tBody.size * 0.3;
            ring.vfxKind = QStringLiteral("ring");
            ring.lifeMs = 380.0;
            ring.color = ab.color;
            m_projectiles.append(ring);
        }
        applyDamage(attackerIndex, target, ab.damage, dirX, ab.knockback, ab.name, ab.color,
                    atk.lore.special == QLatin1String("shield_break"));
    } else {
        atk.abilityCooldownsMs[abilityIndex] = ab.cooldownMs;
        ArenaProjectile proj;
        proj.x = ax;
        proj.y = ay;
        const qreal speed = 640.0 * atk.spd;
        proj.vx = (dx / dist) * speed;
        proj.vy = (dy / dist) * speed - 60.0;
        proj.attackerIndex = attackerIndex;
        proj.targetIndex = target;
        proj.damage = ab.damage;
        proj.knockback = ab.knockback;
        proj.color = ab.color;
        proj.label = ab.name;
        m_projectiles.append(proj);
        spawnPopup(ax, ay - 26, ab.name, ab.color, 650.0);
    }

    applyUniqueSpecial(attackerIndex, target, ab);
    bumpRevision();
    emit visualChanged();
    return true;
}

void ArenaEngine::applyDamage(int attackerIndex, int targetIndex, int damage, qreal dirX,
                              qreal knockback, const QString &label, const QColor &color,
                              bool ignoreShield) {
    if (targetIndex < 0 || targetIndex >= m_fighters.size()) {
        return;
    }
    FighterState &t = m_fighters[targetIndex];
    if (t.koTimerMs > 0.0) {
        return;
    }

    const auto &bodies = m_physics->bodies();
    const qreal cx = bodies[targetIndex].x + bodies[targetIndex].size * 0.5;
    const qreal staggerY = (m_popups.size() % 3) * 14.0;
    const qreal cy = bodies[targetIndex].y - 10 - staggerY;

    // CommandCode 99% Cache Parry.
    if (t.parryReady && attackerIndex >= 0 && attackerIndex < m_fighters.size()) {
        t.parryReady = false;
        spawnPopup(cx, cy, QStringLiteral("CACHE PARRY!"), QColor("#FEF08A"), 950.0);
        m_physics->applyImpulse(attackerIndex, -dirX * 260.0, -180.0, 260.0, 0.5);
        bumpRevision();
        return;
    }

    // Fusion ATK buff (+25%).
    int totalDmg = damage;
    if (attackerIndex >= 0 && attackerIndex < m_fighters.size() &&
        m_fighters[attackerIndex].fusionTimerMs > 0.0) {
        totalDmg = static_cast<int>(totalDmg * 1.25);
    }

    // /grill or Planner defense shred (+30% damage taken).
    if (t.grilledTimerMs > 0.0) {
        totalDmg = static_cast<int>(totalDmg * 1.30);
    }

    bool blocked = false;
    if (t.shieldTimerMs > 0.0 && !ignoreShield) {
        blocked = true;
        totalDmg = std::max(1, totalDmg / 2);
        knockback *= 0.5;
    }

    // Team Combo Synergy: two different teammates hitting within 1500 ms deal bonus damage.
    bool isCombo = false;
    qreal totalKb = knockback;
    if (attackerIndex >= 0 && attackerIndex < m_fighters.size()) {
        const int atkTeam = m_fighters[attackerIndex].teamId;
        if (atkTeam != 0 && atkTeam == m_lastHitTeam && attackerIndex != m_lastHitAttacker &&
            m_lastHitAgeMs <= 1500.0) {
            isCombo = true;
            totalDmg = static_cast<int>(totalDmg * 1.35);
            totalKb = knockback * 1.35;
        }
        m_lastHitTeam = atkTeam;
        m_lastHitAttacker = attackerIndex;
        m_lastHitAgeMs = 0.0;

        const QString memKey = m_fighters[attackerIndex].id + QLatin1Char('>') + t.id;
        m_whoHitWhom[memKey]++;
        m_lastMoveUsed[memKey] = label;
    }

    // Codex Persistent Mode: survive 1 lethal hit at 1 HP once per match.
    if (t.hp - totalDmg <= 0 && t.id == QLatin1String("codex") && !t.persistentUsed) {
        t.persistentUsed = true;
        t.hp = 1;
        spawnPopup(cx, cy - 12, QStringLiteral("PERSISTENT! 1 HP"), QColor("#10A37F"), 1200.0);
        setBubble(targetIndex, QStringLiteral("Persistent mode—I don't go down yet!"), 2200.0);
        logDialogue(targetIndex, QStringLiteral("Persistent mode—I don't go down yet!"));
        bumpRevision();
        return;
    }

    t.hp = std::max(0, t.hp - totalDmg);
    const QString atkName = (attackerIndex >= 0 && attackerIndex < bodies.size())
                                ? bodies[attackerIndex].name.section(QLatin1Char(' '), 0, 0)
                                : QStringLiteral("Agent");

    if (m_physics) {
        const qreal strength = std::clamp(totalDmg / 24.0, 0.35, 1.0);
        m_physics->applyImpulse(targetIndex, dirX * totalKb, -totalKb * 0.58,
                                280.0 + strength * 260.0, strength);
    }

    if (t.hp == 0) {
        t.koTimerMs = kKoDurationMs;
        if (attackerIndex >= 0 && attackerIndex < m_fighters.size()) {
            m_whoKoedWhom[m_fighters[attackerIndex].id + QLatin1Char('>') + t.id]++;
        }
        spawnPopup(cx, cy - 16, QStringLiteral("KO! (10s)"), QColor("#ff4455"), 1400.0);
        postQuip(QStringLiteral("%1 KO'd %2 with %3!").arg(atkName, bodies[targetIndex].name, label));
        // Only pause for Act 3 Epilogue when Story Mode is actually running.
        if (!m_storyTopic.isEmpty() && m_storyAct == StoryAct::Clash &&
            (targetIndex == m_bossIndex || targetIndex == m_leadA || targetIndex == m_leadB)) {
            buildEpilogueScript(attackerIndex, targetIndex);
        }
    } else if (blocked) {
        spawnPopup(cx, cy, QStringLiteral("BLOCK! -%1").arg(totalDmg), QColor("#38BDF8"), 900.0);
        postQuip(QStringLiteral("%1 blocked %2's %3!").arg(bodies[targetIndex].name, atkName, label));
    } else if (isCombo) {
        spawnPopup(cx, cy - 14, QStringLiteral("COMBO! %1 -%2").arg(label).arg(totalDmg),
                   QColor("#FACC15"), 1200.0);
        postQuip(QStringLiteral("TEAM COMBO! %1 followed up with %2!").arg(atkName, label));
    } else {
        spawnPopup(cx, cy, QStringLiteral("%1 -%2").arg(label).arg(totalDmg), color, 900.0);
        postQuip(QStringLiteral("%1 used %2 on %3 (-%4 HP)")
                     .arg(atkName, label, bodies[targetIndex].name)
                     .arg(totalDmg));
        if (m_storyAct == StoryAct::Clash && attackerIndex >= 0 && (m_quipCounter++ % 3) == 0) {
            const int prevHits = hitCount(attackerIndex, targetIndex);
            const QString line =
                (prevHits >= 2)
                    ? QStringLiteral("That's %1 hits with %2, %3!").arg(prevHits).arg(label, atkName)
                    : QStringLiteral("Why you do this, %1?!").arg(atkName);
            setBubble(targetIndex, line, 2000.0);
            logDialogue(targetIndex, line);
        }
    }
    bumpRevision();
}

void ArenaEngine::spawnPopup(qreal x, qreal y, const QString &text, const QColor &color,
                             qreal lifeMs) {
    if (m_popups.size() > 24) {
        m_popups.removeFirst();
    }
    m_popups.append({x, y, text, color, lifeMs});
}

void ArenaEngine::onTick() {
    const qreal dtSec = std::clamp(static_cast<qreal>(m_elapsed.restart()) / 1000.0, 0.0, 0.1);
    stepSimulation(dtSec);
}

void ArenaEngine::stepSimulation(qreal dtSec) {
    if (dtSec <= 0.0 || !m_physics) {
        return;
    }

    const qreal dtMs = dtSec * 1000.0;
    m_lastHitAgeMs += dtMs;
    bool stateDirty = false;
    bool visualDirty = false;

    if (m_arenaActive) {
        updateStoryDirector(dtMs);
    }

    for (int i = 0; i < m_fighters.size(); ++i) {
        FighterState &f = m_fighters[i];
        if (f.koTimerMs > 0.0) {
            f.koTimerMs = std::max(0.0, f.koTimerMs - dtMs);
            stateDirty = true;
            if (f.koTimerMs <= 0.0) {
                f.hp = f.maxHp;
                m_physics->applyImpulse(i, 0.0, -340.0);
                const auto &b = m_physics->bodies()[i];
                spawnPopup(b.x + b.size * 0.5, b.y - 12, QStringLiteral("REVIVE!"),
                           QColor("#22C55E"), 900.0);
                setBubble(i, QStringLiteral("I'm back—round two!"), 1800.0);
                visualDirty = true;
            }
            continue;
        }

        for (qreal &cd : f.abilityCooldownsMs) {
            if (cd > 0.0) {
                cd = std::max(0.0, cd - dtMs);
            }
        }
        if (f.shieldTimerMs > 0.0) {
            f.shieldTimerMs = std::max(0.0, f.shieldTimerMs - dtMs);
            stateDirty = true;
        }
        if (f.shieldCooldownMs > 0.0) {
            f.shieldCooldownMs = std::max(0.0, f.shieldCooldownMs - dtMs);
        }
        if (f.dodgeCooldownMs > 0.0) {
            f.dodgeCooldownMs = std::max(0.0, f.dodgeCooldownMs - dtMs);
        }
        if (f.stunTimerMs > 0.0) {
            f.stunTimerMs = std::max(0.0, f.stunTimerMs - dtMs);
            stateDirty = true;
            continue;
        }
        if (f.grilledTimerMs > 0.0) {
            f.grilledTimerMs = std::max(0.0, f.grilledTimerMs - dtMs);
            stateDirty = true;
        }
        if (f.fusionTimerMs > 0.0) {
            f.fusionTimerMs = std::max(0.0, f.fusionTimerMs - dtMs);
            if (f.fusionTimerMs <= 0.0) {
                f.fusionAllyIndex = -1;
            }
            stateDirty = true;
        }

        // Only fight during Act 2 Clash (NOT during Act 1 Intro argument!).
        if (m_arenaActive && m_storyAct == StoryAct::Clash) {
            if (f.hp <= f.maxHp * 0.55 && f.shieldCooldownMs <= 0.0 && f.shieldTimerMs <= 0.0) {
                f.shieldTimerMs = 650.0;
                f.shieldCooldownMs = 4500.0;
                stateDirty = true;
            }

            f.thinkCooldownMs -= dtMs * f.spd;
            if (f.thinkCooldownMs <= 0.0) {
                int pick = -1;
                for (int a = f.abilities.size() - 1; a >= 0; --a) {
                    if (f.abilityCooldownsMs[a] <= 0.0) {
                        if (f.abilities[a].kind == "heal" && f.hp > f.maxHp * 0.65) {
                            continue;
                        }
                        pick = a;
                        break;
                    }
                }
                if (pick >= 0) {
                    triggerAbility(i, pick);
                }
                f.thinkCooldownMs = 950.0 + ((i * 197) % 450);
            }
        }
    }

    // Sub-agents (Haiku scouts, Astra drone, Bunny coordinator).
    if (!m_subAgents.isEmpty()) {
        updateSubAgents(dtSec);
        visualDirty = true;
    }

    // Advance projectiles & detect hits / dodges / reflects.
    const auto &bodies = m_physics->bodies();
    for (int i = m_projectiles.size() - 1; i >= 0; --i) {
        ArenaProjectile &p = m_projectiles[i];
        p.lifeMs -= dtMs;
        visualDirty = true;
        if (p.lifeMs <= 0.0) {
            m_projectiles.removeAt(i);
            continue;
        }
        if (p.isBeam) {
            continue;
        }
        p.x += p.vx * dtSec;
        p.y += p.vy * dtSec;

        if (p.targetIndex >= 0 && p.targetIndex < bodies.size()) {
            const MascotBody &tb = bodies[p.targetIndex];
            const qreal tx = tb.x + tb.size * 0.5;
            const qreal ty = tb.y + tb.size * 0.5;
            const qreal dist = qHypot(p.x - tx, p.y - ty);
            if (dist < 170.0 && dist > tb.size * 0.55) {
                FighterState &tf = m_fighters[p.targetIndex];
                if (tf.koTimerMs <= 0.0 && tf.dodgeCooldownMs <= 0.0 && tf.spd >= 1.18) {
                    tf.dodgeCooldownMs = 3400.0;
                    m_physics->applyImpulse(p.targetIndex, (p.vx >= 0 ? -1.0 : 1.0) * 180.0, -340.0);
                    spawnPopup(tx, ty - tb.size * 0.6, QStringLiteral("DODGE!"),
                               QColor("#67E8F9"), 750.0);
                    m_projectiles.removeAt(i);
                    continue;
                }
            }
            if (dist < tb.size * 0.45) {
                FighterState &tf = m_fighters[p.targetIndex];
                // Amp Orb Reflect: bounce projectile back at sender!
                if (tf.lore.special == QLatin1String("reflect") && tf.shieldTimerMs > 0.0 &&
                    p.attackerIndex >= 0 && p.attackerIndex != p.targetIndex) {
                    const int origAtk = p.attackerIndex;
                    p.attackerIndex = p.targetIndex;
                    p.targetIndex = origAtk;
                    p.vx = -p.vx;
                    p.vy = -p.vy;
                    p.lifeMs = 1500.0;
                    spawnPopup(tx, ty - 20, QStringLiteral("REFLECT!"), QColor("#FCD34D"), 850.0);
                    continue;
                }
                const qreal dirX = (p.vx >= 0.0) ? 1.0 : -1.0;
                applyDamage(p.attackerIndex, p.targetIndex, p.damage, dirX, p.knockback, p.label,
                            p.color);
                m_projectiles.removeAt(i);
            }
        }
    }

    if (m_arenaActive && m_storyAct == StoryAct::Clash) {
        applyTacticalSteering(dtSec);
    }

    // Float popups upward and expire.
    for (int i = m_popups.size() - 1; i >= 0; --i) {
        m_popups[i].lifeMs -= dtMs;
        m_popups[i].y -= 28.0 * dtSec;
        visualDirty = true;
        if (m_popups[i].lifeMs <= 0.0) {
            m_popups.removeAt(i);
        }
    }

    // Decay comic speech bubbles.
    for (int i = 0; i < m_bubbleTimerMs.size(); ++i) {
        if (m_bubbleTimerMs[i] > 0.0) {
            m_bubbleTimerMs[i] = std::max(0.0, m_bubbleTimerMs[i] - dtMs);
            if (m_bubbleTimerMs[i] <= 0.0) {
                m_bubbleText[i].clear();
                stateDirty = true;
            }
        }
    }

    if (stateDirty) {
        bumpRevision();
    }
    if (visualDirty) {
        emit visualChanged();
    }
}

void ArenaEngine::applyTacticalSteering(qreal dtSec) {
    if (!m_physics || m_fighters.isEmpty()) {
        return;
    }
    const auto &bodies = m_physics->bodies();
    const int n = static_cast<int>(m_fighters.size());

    for (int i = 0; i < n; ++i) {
        const FighterState &f = m_fighters[i];
        if (f.koTimerMs > 0.0 || f.stunTimerMs > 0.0 || bodies[i].grabbed) {
            continue;
        }
        qreal fx = 0.0;
        qreal fy = 0.0;
        const qreal cx = bodies[i].x + bodies[i].size * 0.5;
        const qreal cy = bodies[i].y + bodies[i].size * 0.5;

        const qreal minSep = bodies[i].size * 1.45;
        for (int j = 0; j < n; ++j) {
            if (i == j) {
                continue;
            }
            const qreal ox = cx - (bodies[j].x + bodies[j].size * 0.5);
            const qreal oy = cy - (bodies[j].y + bodies[j].size * 0.5);
            const qreal dist = qHypot(ox, oy);
            if (dist < minSep) {
                const qreal push = (minSep - dist) / minSep * 900.0;
                if (dist > 1.0) {
                    fx += (ox / dist) * push;
                    fy += (oy / dist) * push * 0.35;
                } else {
                    fx += ((i < j) ? -1.0 : 1.0) * 400.0;
                }
            }
        }

        const QRectF bounds = m_physics->bounds();
        const qreal targetLaneY = bounds.height() * (0.18 + 0.58 * ((i % 4) / 3.0));
        fy += std::clamp((targetLaneY - cy) * 1.4, -220.0, 220.0);

        if (cy > bounds.height() - bodies[i].size * 1.2) {
            fy -= 280.0;
        }
        if (cx < 90.0) {
            fx += 280.0;
        } else if (cx > bounds.width() - 90.0) {
            fx -= 280.0;
        }

        const int enemy = findBestTarget(i, false);
        if (enemy >= 0) {
            const qreal ex = bodies[enemy].x + bodies[enemy].size * 0.5;
            const qreal ey = bodies[enemy].y + bodies[enemy].size * 0.5;
            const qreal dx = ex - cx;
            const qreal dy = ey - cy;
            const qreal distX = std::abs(dx);
            const qreal dirX = (dx >= 0.0) ? 1.0 : -1.0;

            if (f.hp < f.maxHp * 0.30) {
                fx -= dirX * 360.0 * f.spd;
                fy -= (dy >= 0.0 ? 120.0 : -120.0);
            } else if (f.role == FighterRole::Tank) {
                if (distX > 180.0) {
                    fx += dirX * 320.0 * f.spd;
                }
                fy += std::clamp(dy * 1.2, -180.0, 180.0);
            } else if (f.role == FighterRole::Support) {
                if (distX < 360.0) {
                    fx -= dirX * 260.0 * f.spd;
                }
            } else {
                if (distX < 240.0) {
                    fx -= dirX * 260.0 * f.spd;
                } else if (distX > 520.0) {
                    fx += dirX * 260.0 * f.spd;
                }
            }
        }

        if (std::abs(fx) > 5.0 || std::abs(fy) > 5.0) {
            m_physics->steerBody(i, fx * dtSec, fy * dtSec, 480.0 * f.spd);
        }
    }
}

void ArenaEngine::bumpRevision() {
    ++m_revision;
    emit stateChanged();
}
