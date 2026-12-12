#pragma once

#include "CompanionItem.h"
#include "DesktopPlatform.h"
#include "entities/Companion.h"

#include <QQuickWindow>

namespace deskbud {

// A small transparent window that follows one companion around the desktop.
class CompanionWindow final : public QQuickWindow, private PointerHandler {
    Q_OBJECT
public:
    // Supplies what the companion can currently perceive.
    using WorldSource = std::function<World()>;

    CompanionWindow(std::unique_ptr<Companion> companion, DesktopPlatform& platform, WorldSource world, bool alwaysOnTop);
    ~CompanionWindow() override;

    // Advances by the elapsed time if a new frame is due. Returns the rate it wants to run at.
    float advance(float dt, float activeRate, float idleRate, float restingRate);
    void present(); // Redraws without advancing time, e.g. after a resize while paused.

    void setShown(bool shown);
    void setPaused(bool paused);
    void setAlwaysOnTop(bool alwaysOnTop);
    void setExcludedFromCapture(bool excluded) { m_platform.setExcludedFromCapture(*this, excluded); }
    void setBudOpacity(double awake, double asleep);
    void setInputEnabled(bool enabled);

    [[nodiscard]] bool isShown() const { return m_shown; }
    [[nodiscard]] bool isPaused() const { return m_paused; }
    [[nodiscard]] Companion& companion() { return *m_companion; }
    [[nodiscard]] const Companion& companion() const { return *m_companion; }
    [[nodiscard]] int vertexCount() { return static_cast<int>(m_item->mesh().vertices.size()); }

Q_SIGNALS:
    void menuRequested(QPoint position);
    void attentionNeeded(); // Input arrived, so the next frame should not wait.

private:
    [[nodiscard]] double wantedOpacity() const;
    void applyOpacity(double opacity);

    void pointerPressed(Vec2 position, double time) override;
    void pointerMoved(Vec2 position, double time) override;
    void pointerReleased(Vec2 position, double time) override;
    void pointerCancelled() override;
    void doubleClicked(Vec2 position) override;
    void contextMenuRequested(Vec2 position) override;

    std::unique_ptr<Companion> m_companion;
    DesktopPlatform& m_platform;
    WorldSource m_world;
    CompanionItem* m_item = nullptr; // Owned by the window's content item.
    std::unique_ptr<InputRegion> m_input;
    std::vector<InputRegion::Polygon> m_polygons;
    QRect m_geometry;
    float m_waiting = 0.0f;
    double m_awakeOpacity = 1.0;
    double m_asleepOpacity = 1.0;
    double m_opacity = 1.0;
    bool m_shown = false;
    bool m_paused = false;
    bool m_inputEnabled = true;
};

} // namespace deskbud
