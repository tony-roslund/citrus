#pragma once

#include <QObject>
#include <QPoint>
#include <QQuickWindow>
#include <QRect>
#include <QSize>

// Configures the QML window as a frameless transparent Wayland layer-shell
// overlay positioned under the Hyprland cursor, updating its Wayland input
// mask and keyboard interactivity as the radial wheel expands or collapses.
class OverlayController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool layerShellActive READ layerShellActive CONSTANT)
    Q_PROPERTY(bool dockMode READ dockMode WRITE setDockMode NOTIFY dockModeChanged)

public:
    explicit OverlayController(QObject *parent = nullptr);

    void attach(QQuickWindow *window, bool startDocked = false);
    bool layerShellActive() const { return m_layerShellActive; }
    bool dockMode() const { return m_dockMode; }
    void setDockMode(bool docked);

    // Positions the overlay centered at the current Hyprland cursor (or on the
    // right screen edge in dock mode).
    Q_INVOKABLE void positionAtCursor();

    // Nudges the floating layer-shell overlay by (dx, dy) logical pixels,
    // clamped inside the active monitor.
    Q_INVOKABLE void moveBy(int dx, int dy);

    // Updates the circular/pill Wayland input region so clicks outside the
    // visible radial wheel pass straight through to underlying apps.
    Q_INVOKABLE void setCircularMask(int diameter);
    Q_INVOKABLE void setPillMask(int width, int height);
    Q_INVOKABLE void clearMask();

    // Switches between Exclusive (instant keyboard shortcuts while wheel is
    // open) and OnDemand (lets underlying file managers stay interactive while
    // grabbing a file to drag onto Citrus).
    Q_INVOKABLE void setExclusiveKeyboard(bool exclusive);

    // Queries Hyprland for the focused monitor's logical rect and cursor pos.
    static bool queryHyprlandCursor(QPoint *cursorOut, QRect *monitorOut);

signals:
    void dockModeChanged();

private:
    void applyLayerGeometry();

    QQuickWindow *m_window = nullptr;
    bool m_layerShellActive = false;
    bool m_dockMode = false;
    int m_left = 100;
    int m_top = 100;
    QSize m_monitorSize{1920, 1080};
};
