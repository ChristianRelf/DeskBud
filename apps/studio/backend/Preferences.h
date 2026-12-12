#pragma once

#include <QColor>
#include <QObject>
#include <QRect>
#include <QSettings>

#include <algorithm>

namespace deskbud {

// Studio's own appearance settings. Everything about Buds and the desktop belongs to the runtime.
class Preferences : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY changed) // "dark", "light" or "system"
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY changed)
    Q_PROPERTY(bool animations READ animations WRITE setAnimations NOTIFY changed)
    Q_PROPERTY(double animationSpeed READ animationSpeed WRITE setAnimationSpeed NOTIFY changed)
    Q_PROPERTY(bool tooltips READ tooltips WRITE setTooltips NOTIFY changed)
    Q_PROPERTY(int tooltipDelay READ tooltipDelay WRITE setTooltipDelay NOTIFY changed) // Milliseconds
    Q_PROPERTY(bool compactSidebar READ compactSidebar WRITE setCompactSidebar NOTIFY changed)
    Q_PROPERTY(QString startPage READ startPage WRITE setStartPage NOTIFY changed) // A page name, or "last".
    Q_PROPERTY(QString lastPage READ lastPage WRITE setLastPage NOTIFY changed)
    Q_PROPERTY(QString dataPath READ dataPath CONSTANT)
public:
    explicit Preferences(const QString& dataPath, QObject* parent = nullptr);

    [[nodiscard]] QString theme() const;
    void setTheme(const QString& theme);
    [[nodiscard]] QColor accent() const;
    void setAccent(const QColor& accent);
    [[nodiscard]] bool animations() const { return m_store.value(QStringLiteral("appearance/animations"), true).toBool(); }
    void setAnimations(bool on) { store(QStringLiteral("appearance/animations"), on); }
    [[nodiscard]] double animationSpeed() const { return std::clamp(m_store.value(QStringLiteral("appearance/animationSpeed"), 1.0).toDouble(), 0.5, 2.0); }
    void setAnimationSpeed(double speed) { store(QStringLiteral("appearance/animationSpeed"), speed); }
    [[nodiscard]] bool tooltips() const { return m_store.value(QStringLiteral("appearance/tooltips"), true).toBool(); }
    void setTooltips(bool on) { store(QStringLiteral("appearance/tooltips"), on); }
    [[nodiscard]] int tooltipDelay() const { return std::clamp(m_store.value(QStringLiteral("appearance/tooltipDelay"), 100).toInt(), 0, 1000); }
    void setTooltipDelay(int delay) { store(QStringLiteral("appearance/tooltipDelay"), delay); }
    [[nodiscard]] bool compactSidebar() const { return m_store.value(QStringLiteral("appearance/compactSidebar"), false).toBool(); }
    void setCompactSidebar(bool compact) { store(QStringLiteral("appearance/compactSidebar"), compact); }
    [[nodiscard]] QString startPage() const { return m_store.value(QStringLiteral("startPage"), QStringLiteral("home")).toString(); }
    void setStartPage(const QString& page) { store(QStringLiteral("startPage"), page); }
    [[nodiscard]] QString lastPage() const { return m_store.value(QStringLiteral("lastPage"), QStringLiteral("home")).toString(); }
    void setLastPage(const QString& page) { store(QStringLiteral("lastPage"), page); }
    [[nodiscard]] QString dataPath() const { return m_dataPath; }

    Q_INVOKABLE [[nodiscard]] QRect windowGeometry() const { return m_store.value(QStringLiteral("window/geometry")).toRect(); }
    Q_INVOKABLE void rememberWindow(const QRect& geometry) { m_store.setValue(QStringLiteral("window/geometry"), geometry); }
    Q_INVOKABLE void openDataFolder() const;

Q_SIGNALS:
    void changed();

private:
    void store(const QString& key, const QVariant& value);

    QString m_dataPath;
    QSettings m_store;
};

} // namespace deskbud
