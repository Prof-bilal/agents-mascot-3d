#pragma once

#include <QAbstractListModel>
#include <QColor>
#include <QElapsedTimer>
#include <QObject>
#include <QRectF>
#include <QString>
#include <QTimer>
#include <QVector>

struct MascotBody {
    QString id;
    QString name;
    QString monogram;
    QColor accentColor;
    qreal x = 0.0;
    qreal y = 0.0;
    qreal vx = 0.0;
    qreal vy = 0.0;
    qreal size = 112.0;
    qreal squashX = 1.0;
    qreal squashY = 1.0;
    qreal tiltDeg = 0.0;
    qreal hurtIntensity = 0.0;
    qreal hurtTimerMs = 0.0;
    bool grabbed = false;
    qreal targetX = 0.0;
    qreal targetY = 0.0;
};

class PhysicsEngine : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(bool sleeping READ isSleeping NOTIFY sleepingChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(qreal gravityScale READ gravityScale WRITE setGravityScale NOTIFY gravityScaleChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        MonogramRole,
        AccentColorRole,
        XRole,
        YRole,
        SizeRole,
        SquashXRole,
        SquashYRole,
        TiltDegRole,
        HurtIntensityRole,
        GrabbedRole,
    };

    static constexpr qreal kFixedDtSec = 0.016;
    static constexpr qreal kMaxAccumSec = 0.100;
    static constexpr qreal kGravity = 1400.0;
    static constexpr qreal kAirDrag = 0.0025;
    static constexpr qreal kHorizDamping = 0.985;
    static constexpr qreal kRestitution = 0.45;
    static constexpr qreal kHurtThreshold = 350.0;
    static constexpr qreal kSleepSpeedEps = 2.0;
    static constexpr qreal kSleepSettleMs = 500.0;
    static constexpr qreal kSpringStiffness = 220.0;
    static constexpr qreal kSpringDamping = 18.0;

    explicit PhysicsEngine(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setBounds(const QRectF &bounds);
    QRectF bounds() const { return m_bounds; }

    void addMascot(const QString &id, const QString &name, const QString &monogram,
                   const QColor &accentColor, qreal size = 112.0);
    void populateDefaultSpikeMascots();

    bool isSleeping() const { return m_sleeping; }
    const QVector<MascotBody> &bodies() const { return m_bodies; }
    qreal gravityScale() const { return m_gravityScale; }
    void setGravityScale(qreal scale);

    Q_INVOKABLE void toggleLowGravity();
    Q_INVOKABLE void triggerShockwave(qreal centerX, qreal centerY, qreal radius = 340.0,
                                        qreal power = 620.0);
    Q_INVOKABLE void celebrate(const QString &agentId);
    Q_INVOKABLE void hurtAgent(const QString &agentId);
    Q_INVOKABLE void setMascotSize(int index, qreal newSize);

    Q_INVOKABLE void grabMascot(int index, qreal pointerX, qreal pointerY);
    Q_INVOKABLE void dragMascot(int index, qreal pointerX, qreal pointerY);
    Q_INVOKABLE void releaseMascot(int index);
    Q_INVOKABLE void wake();
    Q_INVOKABLE QVariantList inputRects(int marginPx = 8) const;

    // Impulse & knockback hooks used by ArenaEngine (reuses single physics simulation).
    void applyImpulse(int index, qreal dvx, qreal dvy, qreal hurtMs = 0.0, qreal hurtStrength = 0.0);
    void steerBody(int index, qreal dvx, qreal dvy, qreal maxSpeed = 480.0);
    void moveBodyTo(int index, qreal x, qreal y);

    // Deterministic step helper exposed for unit testing.
    void stepSimulation(qreal dtSec);

signals:
    void sleepingChanged();
    void countChanged();
    void inputRectsChanged();
    void gravityScaleChanged();
    void shockwaveTriggered(qreal x, qreal y);

private slots:
    void onTick();

private:
    void clampBody(MascotBody &b);
    void emitBodyChanged(int index);
    void enterSleep();

    QRectF m_bounds{0.0, 0.0, 1920.0, 1080.0};
    QVector<MascotBody> m_bodies;
    QTimer m_timer;
    QElapsedTimer m_elapsed;
    qreal m_accumSec = 0.0;
    qreal m_settledMs = 0.0;
    qreal m_gravityScale = 1.0;
    bool m_sleeping = true;
};
