#pragma once

#include <QObject>
#include <QRect>
#include <QVector>
#include <QWindow>

class OverlayController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QRect availableGeometry READ availableGeometry NOTIFY availableGeometryChanged)
    Q_PROPERTY(bool overlayVisible READ overlayVisible WRITE setOverlayVisible NOTIFY
                   overlayVisibleChanged)
    Q_PROPERTY(bool chatFocused READ chatFocused WRITE setChatFocused NOTIFY chatFocusedChanged)

public:
    explicit OverlayController(QObject *parent = nullptr);

    void attachWindow(QWindow *window);

    QRect availableGeometry() const { return m_availableGeometry; }
    bool overlayVisible() const { return m_overlayVisible; }
    void setOverlayVisible(bool visible);

    bool chatFocused() const { return m_chatFocused; }
    void setChatFocused(bool focused);

    Q_INVOKABLE void toggleVisible();
    Q_INVOKABLE void setInputRects(const QVariantList &rects);
    void applyInputRects(const QVector<QRect> &rects);

signals:
    void availableGeometryChanged();
    void overlayVisibleChanged();
    void chatFocusedChanged();

private slots:
    void updateScreenGeometry();

private:
    void applyInteractivity();
    void applyMask();

    QWindow *m_window = nullptr;
    QRect m_availableGeometry{0, 0, 1920, 1080};
    QVector<QRect> m_inputRects;
    bool m_overlayVisible = true;
    bool m_chatFocused = false;
};
