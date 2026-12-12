#pragma once

#include <QColor>
#include <QObject>
#include <QRect>
#include <QSettings>

namespace deskbud {

// Studio's own appearance settings. Everything about Buds and the desktop belongs to the runtime.
class Preferences : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY changed) // "dark", "light" or "system"
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY changed)
    Q_PROPERTY(QString dataPath READ dataPath CONSTANT)
public:
    explicit Preferences(const QString& dataPath, QObject* parent = nullptr);

    [[nodiscard]] QString theme() const;
    void setTheme(const QString& theme);
    [[nodiscard]] QColor accent() const;
    void setAccent(const QColor& accent);
    [[nodiscard]] QString dataPath() const { return m_dataPath; }

    Q_INVOKABLE [[nodiscard]] QRect windowGeometry() const { return m_store.value(QStringLiteral("window/geometry")).toRect(); }
    Q_INVOKABLE void rememberWindow(const QRect& geometry) { m_store.setValue(QStringLiteral("window/geometry"), geometry); }
    Q_INVOKABLE void openDataFolder() const;

Q_SIGNALS:
    void changed();

private:
    QString m_dataPath;
    QSettings m_store;
};

} // namespace deskbud
