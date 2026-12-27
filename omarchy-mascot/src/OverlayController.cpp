#include "OverlayController.h"

#include <LayerShellQt/Window>
#include <QGuiApplication>
#include <QRegion>
#include <QScreen>
#include <QVariantMap>

OverlayController::OverlayController(QObject *parent) : QObject(parent) {}

void OverlayController::attachWindow(QWindow *window) {
    m_window = window;
    if (!m_window) {
        return;
    }

    if (auto *layerWindow = LayerShellQt::Window::get(m_window)) {
        layerWindow->setLayer(LayerShellQt::Window::LayerTop);
        layerWindow->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom |
            LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
        layerWindow->setExclusiveZone(0);
        layerWindow->setScope(QStringLiteral("omarchy-mascot"));
        layerWindow->setKeyboardInteractivity(
            LayerShellQt::Window::KeyboardInteractivityNone);
    }

    connect(m_window, &QWindow::screenChanged, this, &OverlayController::updateScreenGeometry);
    if (QScreen *screen = m_window->screen() ? m_window->screen() : QGuiApplication::primaryScreen()) {
        connect(screen, &QScreen::availableGeometryChanged, this,
                &OverlayController::updateScreenGeometry);
        connect(screen, &QScreen::geometryChanged, this,
                &OverlayController::updateScreenGeometry);
    }

    updateScreenGeometry();
    applyInteractivity();
    applyMask();
    m_window->setVisible(m_overlayVisible);
}

void OverlayController::setOverlayVisible(bool visible) {
    if (m_overlayVisible == visible) {
        return;
    }
    m_overlayVisible = visible;
    if (m_window) {
        m_window->setVisible(m_overlayVisible);
        if (m_overlayVisible) {
            applyMask();
        }
    }
    emit overlayVisibleChanged();
}

void OverlayController::setChatFocused(bool focused) {
    if (m_chatFocused == focused) {
        return;
    }
    m_chatFocused = focused;
    applyInteractivity();
    emit chatFocusedChanged();
}

void OverlayController::toggleVisible() { setOverlayVisible(!m_overlayVisible); }

void OverlayController::setInputRects(const QVariantList &rects) {
    QVector<QRect> parsed;
    parsed.reserve(rects.size());
    for (const QVariant &v : rects) {
        if (v.canConvert<QRect>()) {
            parsed.append(v.toRect());
        } else if (v.typeId() == QMetaType::QVariantMap) {
            const auto m = v.toMap();
            parsed.append(QRect(m.value(QStringLiteral("x")).toInt(),
                                m.value(QStringLiteral("y")).toInt(),
                                m.value(QStringLiteral("width")).toInt(),
                                m.value(QStringLiteral("height")).toInt()));
        }
    }
    applyInputRects(parsed);
}

void OverlayController::applyInputRects(const QVector<QRect> &rects) {
    m_inputRects = rects;
    applyMask();
}

void OverlayController::updateScreenGeometry() {
    QScreen *screen =
        (m_window && m_window->screen()) ? m_window->screen() : QGuiApplication::primaryScreen();
    if (!screen) {
        return;
    }
    const QRect avail = screen->availableGeometry();
    if (avail != m_availableGeometry) {
        m_availableGeometry = avail;
        emit availableGeometryChanged();
    }
}

void OverlayController::applyInteractivity() {
    if (!m_window) {
        return;
    }
    if (auto *layerWindow = LayerShellQt::Window::get(m_window)) {
        layerWindow->setKeyboardInteractivity(
            m_chatFocused ? LayerShellQt::Window::KeyboardInteractivityOnDemand
                          : LayerShellQt::Window::KeyboardInteractivityNone);
    }
}

void OverlayController::applyMask() {
    if (!m_window) {
        return;
    }

    QRegion region;
    for (const QRect &r : m_inputRects) {
        if (!r.isEmpty()) {
            region |= r;
        }
    }

    // Empty QRegion() passed to QWindow::setMask() on Qt 6 Wayland can fall back
    // to capturing the entire surface. Mark transparent-for-input instead.
    if (region.isEmpty()) {
        m_window->setFlag(Qt::WindowTransparentForInput, true);
        m_window->setMask(QRegion(QRect(0, 0, 1, 1)));
    } else {
        m_window->setFlag(Qt::WindowTransparentForInput, false);
        m_window->setMask(region);
    }
}
