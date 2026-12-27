#include "PhysicsEngine.h"

#include <QVariantMap>
#include <QtMath>
#include <algorithm>

PhysicsEngine::PhysicsEngine(QObject *parent) : QAbstractListModel(parent) {
    m_timer.setInterval(16);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &PhysicsEngine::onTick);
}

int PhysicsEngine::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_bodies.size());
}

QVariant PhysicsEngine::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_bodies.size()) {
        return {};
    }
    const MascotBody &b = m_bodies.at(index.row());
    switch (role) {
    case IdRole:
        return b.id;
    case NameRole:
        return b.name;
    case MonogramRole:
        return b.monogram;
    case AccentColorRole:
        return b.accentColor;
    case XRole:
        return b.x;
    case YRole:
        return b.y;
    case SizeRole:
        return b.size;
    case SquashXRole:
        return b.squashX;
    case SquashYRole:
        return b.squashY;
    case TiltDegRole:
        return b.tiltDeg;
    case HurtIntensityRole:
        return b.hurtIntensity;
    case GrabbedRole:
        return b.grabbed;
    default:
        return {};
    }
}

QHash<int, QByteArray> PhysicsEngine::roleNames() const {
    return {
        {IdRole, "mascotId"},
        {NameRole, "name"},
        {MonogramRole, "monogram"},
        {AccentColorRole, "accentColor"},
        {XRole, "posX"},
        {YRole, "posY"},
        {SizeRole, "size"},
        {SquashXRole, "squashX"},
        {SquashYRole, "squashY"},
        {TiltDegRole, "tiltDeg"},
        {HurtIntensityRole, "hurtIntensity"},
        {GrabbedRole, "grabbed"},
    };
}

void PhysicsEngine::setBounds(const QRectF &bounds) {
    if (bounds.isEmpty() || bounds == m_bounds) {
        return;
    }
    m_bounds = bounds;
    for (int i = 0; i < m_bodies.size(); ++i) {
        clampBody(m_bodies[i]);
        emitBodyChanged(i);
    }
    emit inputRectsChanged();
}

void PhysicsEngine::addMascot(const QString &id, const QString &name, const QString &monogram,
                              const QColor &accentColor, qreal size) {
    const int row = static_cast<int>(m_bodies.size());
    beginInsertRows(QModelIndex(), row, row);

    MascotBody b;
    b.id = id;
    b.name = name;
    b.monogram = monogram;
    b.accentColor = accentColor;
    b.size = size;
    const qreal spacing = size + 24.0;
    const qreal rightMargin = 40.0;
    b.x = m_bounds.right() - rightMargin - size - row * spacing;
    b.y = m_bounds.bottom() - size;
    clampBody(b);

    m_bodies.append(b);
    endInsertRows();
    emit countChanged();
    emit inputRectsChanged();
}

void PhysicsEngine::populateDefaultSpikeMascots() {
    addMascot(QStringLiteral("claude"), QStringLiteral("Claude Code"), QStringLiteral("CC"),
              QColor(QStringLiteral("#D97757")), 112.0);
    addMascot(QStringLiteral("codex"), QStringLiteral("Codex"), QStringLiteral("CX"),
              QColor(QStringLiteral("#10A37F")), 112.0);
    addMascot(QStringLiteral("gemini"), QStringLiteral("Gemini CLI"), QStringLiteral("GM"),
              QColor(QStringLiteral("#4E8DF5")), 112.0);
}

void PhysicsEngine::grabMascot(int index, qreal pointerX, qreal pointerY) {
    if (index < 0 || index >= m_bodies.size()) {
        return;
    }
    MascotBody &b = m_bodies[index];
    b.grabbed = true;
    b.targetX = pointerX - b.size * 0.5;
    b.targetY = pointerY - b.size * 0.5;
    emitBodyChanged(index);
    wake();
}

void PhysicsEngine::dragMascot(int index, qreal pointerX, qreal pointerY) {
    if (index < 0 || index >= m_bodies.size()) {
        return;
    }
    MascotBody &b = m_bodies[index];
    b.targetX = pointerX - b.size * 0.5;
    b.targetY = pointerY - b.size * 0.5;
    wake();
}

void PhysicsEngine::releaseMascot(int index) {
    if (index < 0 || index >= m_bodies.size()) {
        return;
    }
    m_bodies[index].grabbed = false;
    emitBodyChanged(index);
    wake();
}

void PhysicsEngine::applyImpulse(int index, qreal dvx, qreal dvy, qreal hurtMs,
                                 qreal hurtStrength) {
    if (index < 0 || index >= m_bodies.size()) {
        return;
    }
    MascotBody &b = m_bodies[index];
    if (b.grabbed) {
        return;
    }
    b.vx += dvx;
    b.vy += dvy;
    if (hurtMs > 0.0) {
        b.hurtTimerMs = std::max(b.hurtTimerMs, hurtMs);
        b.hurtIntensity = std::max(b.hurtIntensity, std::clamp(hurtStrength, 0.25, 1.0));
        b.squashX = 1.0 + std::clamp(hurtStrength, 0.2, 1.0) * 0.24;
        b.squashY = 1.0 - std::clamp(hurtStrength, 0.2, 1.0) * 0.18;
    }
    emitBodyChanged(index);
    wake();
}

void PhysicsEngine::steerBody(int index, qreal dvx, qreal dvy, qreal maxSpeed) {
    if (index < 0 || index >= m_bodies.size()) {
        return;
    }
    MascotBody &b = m_bodies[index];
    if (b.grabbed) {
        return;
    }
    b.vx = std::clamp(b.vx + dvx, -maxSpeed, maxSpeed);
    b.vy = std::clamp(b.vy + dvy, -maxSpeed * 1.15, maxSpeed * 1.15);
    wake();
}

void PhysicsEngine::moveBodyTo(int index, qreal x, qreal y) {
    if (index < 0 || index >= m_bodies.size()) {
        return;
    }
    MascotBody &b = m_bodies[index];
    b.x = x;
    b.y = y;
    b.vx = 0.0;
    b.vy = 0.0;
    clampBody(b);
    emitBodyChanged(index);
    emit inputRectsChanged();
}

void PhysicsEngine::setGravityScale(qreal scale) {
    const qreal clamped = std::clamp(scale, 0.1, 2.0);
    if (qFuzzyCompare(m_gravityScale, clamped)) {
        return;
    }
    m_gravityScale = clamped;
    emit gravityScaleChanged();
    wake();
}

void PhysicsEngine::toggleLowGravity() {
    setGravityScale(m_gravityScale < 0.5 ? 1.0 : 0.22);
    // Give everyone a tiny float nudge so Space Mode feels instant.
    if (m_gravityScale < 0.5) {
        for (int i = 0; i < m_bodies.size(); ++i) {
            applyImpulse(i, (i % 2 == 0 ? 1.0 : -1.0) * 140.0, -260.0);
        }
    }
}

void PhysicsEngine::triggerShockwave(qreal centerX, qreal centerY, qreal radius, qreal power) {
    for (int i = 0; i < m_bodies.size(); ++i) {
        const MascotBody &b = m_bodies[i];
        const qreal dx = (b.x + b.size * 0.5) - centerX;
        const qreal dy = (b.y + b.size * 0.5) - centerY;
        const qreal dist = qHypot(dx, dy);
        if (dist > radius) {
            continue;
        }
        const qreal falloff = 1.0 - (dist / radius) * 0.6;
        const qreal dirX = (dist > 1.0) ? (dx / dist) : ((i % 2 == 0) ? 1.0 : -1.0);
        applyImpulse(i, dirX * power * falloff * 0.75, -power * falloff, 320.0, 0.65 * falloff);
    }
    emit shockwaveTriggered(centerX, centerY);
    wake();
}

void PhysicsEngine::celebrate(const QString &agentId) {
    for (int i = 0; i < m_bodies.size(); ++i) {
        if (m_bodies[i].id == agentId) {
            applyImpulse(i, 0.0, -520.0);
            m_bodies[i].squashX = 0.86;
            m_bodies[i].squashY = 1.18;
            emitBodyChanged(i);
            return;
        }
    }
}

void PhysicsEngine::hurtAgent(const QString &agentId) {
    for (int i = 0; i < m_bodies.size(); ++i) {
        if (m_bodies[i].id == agentId) {
            applyImpulse(i, (i % 2 == 0 ? -1.0 : 1.0) * 240.0, -260.0, 520.0, 0.9);
            return;
        }
    }
}

void PhysicsEngine::setMascotSize(int index, qreal newSize) {
    if (index < 0 || index >= m_bodies.size()) {
        return;
    }
    m_bodies[index].size = std::clamp(newSize, 48.0, 220.0);
    clampBody(m_bodies[index]);
    emitBodyChanged(index);
    emit dataChanged(this->index(index), this->index(index), {SizeRole});
    emit inputRectsChanged();
}

void PhysicsEngine::wake() {
    m_settledMs = 0.0;
    if (m_sleeping) {
        m_sleeping = false;
        emit sleepingChanged();
        m_elapsed.start();
        m_accumSec = 0.0;
        m_timer.start();
    }
}

QVariantList PhysicsEngine::inputRects(int marginPx) const {
    QVariantList out;
    out.reserve(m_bodies.size());
    for (const MascotBody &b : m_bodies) {
        QVariantMap rect;
        rect.insert(QStringLiteral("x"), qFloor(b.x) - marginPx);
        rect.insert(QStringLiteral("y"), qFloor(b.y) - marginPx);
        rect.insert(QStringLiteral("width"), qCeil(b.size) + marginPx * 2);
        rect.insert(QStringLiteral("height"), qCeil(b.size) + marginPx * 2);
        out.append(rect);
    }
    return out;
}

void PhysicsEngine::onTick() {
    const qreal realDt = static_cast<qreal>(m_elapsed.restart()) / 1000.0;
    m_accumSec = std::min(m_accumSec + std::max(0.0, realDt), kMaxAccumSec);

    while (m_accumSec >= kFixedDtSec) {
        stepSimulation(kFixedDtSec);
        m_accumSec -= kFixedDtSec;
    }
}

void PhysicsEngine::stepSimulation(qreal dtSec) {
    if (dtSec <= 0.0) {
        return;
    }

    bool anyActive = false;
    for (int i = 0; i < m_bodies.size(); ++i) {
        MascotBody &b = m_bodies[i];

        if (b.grabbed) {
            const qreal ax = (b.targetX - b.x) * kSpringStiffness - b.vx * kSpringDamping;
            const qreal ay = (b.targetY - b.y) * kSpringStiffness - b.vy * kSpringDamping;
            b.vx += ax * dtSec;
            b.vy += ay * dtSec;
            b.x += b.vx * dtSec;
            b.y += b.vy * dtSec;
            b.tiltDeg = std::clamp(b.vx * 0.018, -18.0, 18.0);
            b.squashX = 1.0 + std::clamp(std::abs(b.vx) * 0.00018, 0.0, 0.14);
            b.squashY = 1.0 / b.squashX;
            anyActive = true;
        } else {
            // Balloon gravity opposed by quadratic air drag (scaled by gravityScale for Low-G mode).
            const qreal dragY = kAirDrag * b.vy * std::abs(b.vy);
            b.vy += (kGravity * m_gravityScale - dragY) * dtSec;
            b.vx *= kHorizDamping;

            b.x += b.vx * dtSec;
            b.y += b.vy * dtSec;

            // Wall bounces.
            if (b.x < m_bounds.left()) {
                b.x = m_bounds.left();
                b.vx = std::abs(b.vx) * kRestitution;
            } else if (b.x + b.size > m_bounds.right()) {
                b.x = m_bounds.right() - b.size;
                b.vx = -std::abs(b.vx) * kRestitution;
            }

            // Ceiling bounce.
            if (b.y < m_bounds.top()) {
                b.y = m_bounds.top();
                b.vy = std::abs(b.vy) * kRestitution;
            }

            // Floor bounce + velocity-scaled hurt reaction.
            const qreal floorY = m_bounds.bottom() - b.size;
            if (b.y >= floorY) {
                const qreal impactVy = b.vy;
                b.y = floorY;
                if (impactVy > kHurtThreshold) {
                    const qreal strength = std::clamp((impactVy - kHurtThreshold) / 700.0, 0.25, 1.0);
                    b.hurtIntensity = strength;
                    b.hurtTimerMs = 250.0 + strength * 350.0;
                    b.squashX = 1.0 + strength * 0.28;
                    b.squashY = 1.0 - strength * 0.22;
                }
                if (std::abs(impactVy) > 45.0) {
                    b.vy = -std::abs(impactVy) * kRestitution;
                } else {
                    b.vy = 0.0;
                }
            }

            // Relax squash/tilt back toward neutral.
            const qreal relax = std::min(1.0, dtSec * 10.0);
            b.squashX += (1.0 - b.squashX) * relax;
            b.squashY += (1.0 - b.squashY) * relax;
            b.tiltDeg += (std::clamp(b.vx * 0.015, -14.0, 14.0) - b.tiltDeg) * relax;
        }

        if (b.hurtTimerMs > 0.0) {
            b.hurtTimerMs = std::max(0.0, b.hurtTimerMs - dtSec * 1000.0);
            b.hurtIntensity = (b.hurtTimerMs > 0.0) ? std::min(1.0, b.hurtTimerMs / 400.0) : 0.0;
            anyActive = true;
        }

        const qreal speed = qHypot(b.vx, b.vy);
        const bool onFloor = (b.y >= m_bounds.bottom() - b.size - 0.5);
        if (speed >= kSleepSpeedEps || !onFloor || std::abs(b.squashX - 1.0) > 0.005 ||
            std::abs(b.tiltDeg) > 0.2) {
            anyActive = true;
        }

        emitBodyChanged(i);
    }

    emit inputRectsChanged();

    if (anyActive) {
        m_settledMs = 0.0;
    } else {
        m_settledMs += dtSec * 1000.0;
        if (m_settledMs >= kSleepSettleMs) {
            enterSleep();
        }
    }
}

void PhysicsEngine::clampBody(MascotBody &b) {
    const qreal maxX = std::max(m_bounds.left(), m_bounds.right() - b.size);
    const qreal maxY = std::max(m_bounds.top(), m_bounds.bottom() - b.size);
    b.x = std::clamp(b.x, m_bounds.left(), maxX);
    b.y = std::clamp(b.y, m_bounds.top(), maxY);
}

void PhysicsEngine::emitBodyChanged(int index) {
    const QModelIndex idx = this->index(index);
    emit dataChanged(idx, idx,
                     {XRole, YRole, SquashXRole, SquashYRole, TiltDegRole, HurtIntensityRole,
                      GrabbedRole});
}

void PhysicsEngine::enterSleep() {
    for (int i = 0; i < m_bodies.size(); ++i) {
        MascotBody &b = m_bodies[i];
        b.vx = 0.0;
        b.vy = 0.0;
        b.squashX = 1.0;
        b.squashY = 1.0;
        b.tiltDeg = 0.0;
        b.hurtIntensity = 0.0;
        b.hurtTimerMs = 0.0;
        emitBodyChanged(i);
    }
    m_timer.stop();
    if (!m_sleeping) {
        m_sleeping = true;
        emit sleepingChanged();
    }
    emit inputRectsChanged();
}
