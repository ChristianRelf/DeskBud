#pragma once

#include "CompanionWindow.h"
#include "DesktopPlatform.h"
#include "PerformanceMonitor.h"
#include "assets/CharacterLibrary.h"
#include "persistence/Database.h"

#include <QTimer>

#include <functional>
#include <memory>
#include <vector>

namespace deskbud {

// Runs the desktop: owns the active companions, paces their updates and persists their state.
class RuntimeController : public QObject {
    Q_OBJECT
public:
    RuntimeController(std::unique_ptr<DesktopPlatform> platform, std::unique_ptr<Database> database, QStringList characterDirectories);
    ~RuntimeController() override;

    void start();            // Restores the last session, or introduces the default character.
    void save();
    void enableStatistics();

    bool spawn(const QString& characterId);
    void duplicate(CompanionWindow& window);
    void despawn(CompanionWindow& window);
    void despawnAll();
    void resize(CompanionWindow& window, float scale);
    [[nodiscard]] CompanionWindow* findBud(const QString& instanceId) const;

    void reloadCharacter(const QString& characterId); // Applies edits to Buds already on the desktop.
    void removeCharacter(const QString& characterId);

    void setHidden(bool hidden);
    void setPaused(bool paused);
    void setFocusMode(bool enabled);
    void bringBack(CompanionWindow& window); // Drops it in from the top of the primary monitor.
    void recover();                          // Makes every companion visible, reachable and clickable.
    void changeSettings(const std::function<void(Settings&)>& change);

    [[nodiscard]] const Settings& settings() const { return m_settings; }
    [[nodiscard]] bool isHidden() const { return m_hidden; }
    [[nodiscard]] bool isPaused() const { return m_paused; }
    [[nodiscard]] bool isFocusMode() const { return m_focusMode; }
    [[nodiscard]] DesktopPlatform& platform() { return *m_platform; }
    [[nodiscard]] CharacterLibrary& library() { return m_library; }
    [[nodiscard]] const std::vector<std::unique_ptr<CompanionWindow>>& windows() const { return m_windows; }

    void requestFrame(); // Runs the next update as soon as possible.

Q_SIGNALS:
    void companionMenuRequested(CompanionWindow* window, QPoint position);
    void problem(const QString& title, const QString& message);

private:
    [[nodiscard]] World world() const;
    bool addCompanion(CompanionState state, bool restored);
    void tick();
    void schedule(float rate);
    void applySettings(CompanionWindow& window);
    [[nodiscard]] std::vector<Monitor> usableMonitors() const;
    void updateVisibility();
    void housekeeping();
    void observeSurroundings(); // Power and time of day.
    void refreshMonitors();

    std::unique_ptr<DesktopPlatform> m_platform;
    std::unique_ptr<Database> m_database;
    CharacterLibrary m_library;
    Settings m_settings;
    DesktopSpace m_desktop;
    std::vector<std::unique_ptr<CompanionWindow>> m_windows;
    PerformanceMonitor* m_monitor = nullptr;

    QTimer m_frameTimer;
    QTimer m_housekeepingTimer;
    double m_lastTick = 0.0;
    double m_lastSave = 0.0;
    bool m_restarted = true;  // The next tick must not count the time spent stopped.
    bool m_hidden = false;
    bool m_paused = false;
    bool m_focusMode = false;
    bool m_onBattery = false;
    bool m_night = false;
};

} // namespace deskbud
