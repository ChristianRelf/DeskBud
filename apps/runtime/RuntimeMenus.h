#pragma once

#include "MenuStyle.h"
#include "RuntimeController.h"
#include "StudioService.h"

#include <QSystemTrayIcon>

namespace deskbud {

// The tray icon and the menus opened from it and from each companion.
class RuntimeMenus : public QObject {
    Q_OBJECT
public:
    RuntimeMenus(RuntimeController& controller, StudioService& studio, QObject* parent = nullptr);

    void openCompanionMenu(CompanionWindow* window, QPoint position);
    void showMessage(const QString& title, const QString& message);

Q_SIGNALS:
    void quitRequested();

private:
    void fillTrayMenu();
    void fillSettingsMenu(QMenu& menu, const MenuStyle& style);
    void addToggle(QMenu& menu, const QString& title, bool Settings::*field);
    template <typename T>
    void addChoices(QMenu& menu, const QString& title, const MenuStyle& style, T Settings::*field,
                    std::initializer_list<std::pair<QString, T>> choices);
    void setClickThrough(bool enabled);
    [[nodiscard]] bool isActive(const CompanionWindow* window) const;

    RuntimeController& m_controller;
    StudioService& m_studio;
    QMenu m_trayMenu;
    QSystemTrayIcon m_tray;
};

} // namespace deskbud
