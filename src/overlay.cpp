#include "overlay.h"

#include <LayerShellQt/Window>

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMargins>
#include <QProcess>
#include <QRegion>
#include <QScreen>
#include <QStandardPaths>
#include <algorithm>
#include <cmath>

namespace {
constexpr int kOverlaySize = 420;
constexpr int kEdgePadding = 16;
}

OverlayController::OverlayController(QObject *parent) : QObject(parent) {}

bool OverlayController::queryHyprlandCursor(QPoint *cursorOut, QRect *monitorOut) {
    if (qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE"))
        return false;
    const QString hyprctl = QStandardPaths::findExecutable("hyprctl");
    if (hyprctl.isEmpty())
        return false;

    QProcess posProc;
    posProc.start(hyprctl, {"cursorpos"});
    if (!posProc.waitForFinished(400) || posProc.exitCode() != 0)
        return false;
    const QStringList parts = QString::fromUtf8(posProc.readAllStandardOutput()).trimmed().split(',');
    if (parts.size() != 2)
        return false;
    bool okX = false, okY = false;
    const int cx = parts[0].trimmed().toInt(&okX);
    const int cy = parts[1].trimmed().toInt(&okY);
    if (!okX || !okY)
        return false;

    QRect focusedMonitor(0, 0, 1920, 1080);
    QProcess monProc;
    monProc.start(hyprctl, {"-j", "monitors"});
    if (monProc.waitForFinished(400) && monProc.exitCode() == 0) {
        const QJsonArray arr = QJsonDocument::fromJson(monProc.readAllStandardOutput()).array();
        for (const QJsonValue &val : arr) {
            const QJsonObject m = val.toObject();
            if (!m.value("focused").toBool())
                continue;
            const double scale = std::max(0.5, m.value("scale").toDouble(1.0));
            const int x = m.value("x").toInt();
            const int y = m.value("y").toInt();
            const int w = static_cast<int>(std::round(m.value("width").toInt(1920) / scale));
            const int h = static_cast<int>(std::round(m.value("height").toInt(1080) / scale));
            focusedMonitor = QRect(x, y, w, h);
            break;
        }
    }

    if (cursorOut)
        *cursorOut = QPoint(cx, cy);
    if (monitorOut)
        *monitorOut = focusedMonitor;
    return true;
}

void OverlayController::attach(QQuickWindow *window, bool startDocked) {
    m_window = window;
    m_dockMode = startDocked;
    if (!m_window)
        return;

    // Only activate Wayland layer-shell when actually running on Wayland
    // (offscreen tests and screenshot harness stay standard QQuickWindow).
    const QString platform = QGuiApplication::platformName();
    if (!platform.contains("wayland", Qt::CaseInsensitive))
        return;

    auto *layerWin = LayerShellQt::Window::get(m_window);
    if (!layerWin)
        return;

    m_layerShellActive = true;
    layerWin->setLayer(LayerShellQt::Window::LayerOverlay);
    layerWin->setScope("citrus");
    layerWin->setExclusiveZone(0);
    layerWin->setDesiredSize(QSize(kOverlaySize, kOverlaySize));
    layerWin->setWantsToBeOnActiveScreen(true);
    layerWin->setActivateOnShow(true);
    layerWin->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);

    applyLayerGeometry();
}

void OverlayController::setDockMode(bool docked) {
    if (m_dockMode == docked)
        return;
    m_dockMode = docked;
    applyLayerGeometry();
    emit dockModeChanged();
}

void OverlayController::positionAtCursor() {
    applyLayerGeometry();
}

void OverlayController::applyLayerGeometry() {
    if (!m_window || !m_layerShellActive)
        return;

    auto *layerWin = LayerShellQt::Window::get(m_window);
    if (!layerWin)
        return;

    if (m_dockMode) {
        layerWin->setAnchors(LayerShellQt::Window::AnchorRight);
        layerWin->setMargins(QMargins(0, 0, kEdgePadding, 0));
        return;
    }

    QPoint cursor;
    QRect mon;
    if (queryHyprlandCursor(&cursor, &mon)) {
        m_monitorSize = mon.size();
        const int localX = cursor.x() - mon.x();
        const int localY = cursor.y() - mon.y();
        const int w = m_window->width() > 0 ? m_window->width() : kOverlaySize;
        const int h = m_window->height() > 0 ? m_window->height() : kOverlaySize;
        const int maxLeft = std::max(kEdgePadding, mon.width() - w - kEdgePadding);
        const int maxTop = std::max(kEdgePadding + 24, mon.height() - h - kEdgePadding);
        m_left = std::clamp(localX - w / 2, kEdgePadding, maxLeft);
        m_top = std::clamp(localY - h / 2, kEdgePadding + 24, maxTop);
        layerWin->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop) |
                             LayerShellQt::Window::AnchorLeft);
        layerWin->setMargins(QMargins(m_left, m_top, 0, 0));
    } else {
        // Fallback: centered on the active screen.
        layerWin->setAnchors(LayerShellQt::Window::AnchorNone);
        layerWin->setMargins(QMargins(0, 0, 0, 0));
    }
}

void OverlayController::moveBy(int dx, int dy) {
    if (!m_window || !m_layerShellActive || (dx == 0 && dy == 0))
        return;

    auto *layerWin = LayerShellQt::Window::get(m_window);
    if (!layerWin)
        return;

    m_dockMode = false;
    const int w = m_window->width() > 0 ? m_window->width() : kOverlaySize;
    const int h = m_window->height() > 0 ? m_window->height() : kOverlaySize;
    const int maxLeft = std::max(kEdgePadding, m_monitorSize.width() - w - kEdgePadding);
    const int maxTop = std::max(kEdgePadding + 24, m_monitorSize.height() - h - kEdgePadding);

    // Allow the compact orb/wheel to move closer to edges by using a small margin.
    m_left = std::clamp(m_left + dx, -80, maxLeft + 80);
    m_top = std::clamp(m_top + dy, 0, maxTop + 80);

    layerWin->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop) |
                         LayerShellQt::Window::AnchorLeft);
    layerWin->setMargins(QMargins(m_left, m_top, 0, 0));
    m_window->requestUpdate();
}

void OverlayController::setCircularMask(int diameter) {
    if (!m_window || !m_layerShellActive)
        return;
    const int d = std::clamp(diameter, 80, std::min(m_window->width(), m_window->height()));
    const int x = (m_window->width() - d) / 2;
    const int y = (m_window->height() - d) / 2;
    m_window->setMask(QRegion(x, y, d, d, QRegion::Ellipse));
}

void OverlayController::setPillMask(int width, int height) {
    if (!m_window || !m_layerShellActive)
        return;
    const int w = std::clamp(width, 120, m_window->width());
    const int h = std::clamp(height, 48, m_window->height());
    const int x = (m_window->width() - w) / 2;
    const int y = (m_window->height() - h) / 2;
    m_window->setMask(QRegion(x, y, w, h, QRegion::Rectangle));
}

void OverlayController::clearMask() {
    if (!m_window || !m_layerShellActive)
        return;
    m_window->setMask(QRegion());
}

void OverlayController::setExclusiveKeyboard(bool exclusive) {
    if (!m_window || !m_layerShellActive)
        return;
    auto *layerWin = LayerShellQt::Window::get(m_window);
    if (!layerWin)
        return;
    layerWin->setKeyboardInteractivity(
        exclusive ? LayerShellQt::Window::KeyboardInteractivityExclusive
                  : LayerShellQt::Window::KeyboardInteractivityOnDemand);
}
