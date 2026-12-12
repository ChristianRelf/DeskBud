#pragma once

#include "ipc/JsonChannel.h"
#include "persistence/Settings.h"

#include <QAbstractListModel>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace deskbud {

// Buds currently on the desktop. Rows are updated in place, so controls in a list keep their state.
class ActiveBudsModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revised) // Grows with every change, for bindings that use find().
public:
    using QAbstractListModel::QAbstractListModel;

    void update(const QList<QVariantMap>& buds);
    [[nodiscard]] int count() const { return static_cast<int>(m_buds.size()); }
    [[nodiscard]] int revision() const { return m_revision; }
    Q_INVOKABLE [[nodiscard]] QVariantMap find(const QString& budId) const; // The first Bud if there is no such id.
    Q_INVOKABLE [[nodiscard]] int countOf(const QString& characterId) const;

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : count(); }
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();
    void revised();

private:
    QList<QVariantMap> m_buds;
    int m_revision = 0;
};

// Studio's view of the running desktop companion: its live state, and commands to change it.
class RuntimeLink : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)
    Q_PROPERTY(bool starting READ isStarting NOTIFY connectedChanged)
    Q_PROPERTY(deskbud::ActiveBudsModel* buds READ buds CONSTANT)
    Q_PROPERTY(bool hidden READ isHidden NOTIFY stateChanged)
    Q_PROPERTY(bool paused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(bool focusMode READ isFocusMode NOTIFY stateChanged)
    Q_PROPERTY(bool launchAtStartup READ launchesAtStartup NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap defaults READ defaults CONSTANT) // Every setting as it is after a reset.
    Q_PROPERTY(QVariantMap usage READ usage NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap capabilities READ capabilities NOTIFY stateChanged)
    Q_PROPERTY(int monitors READ monitors NOTIFY stateChanged)
public:
    explicit RuntimeLink(QString socketName, QObject* parent = nullptr);

    [[nodiscard]] bool isConnected() const { return !m_state.isEmpty(); }
    [[nodiscard]] bool isStarting() const { return m_starting && !isConnected(); }
    [[nodiscard]] ActiveBudsModel* buds() { return &m_buds; }
    [[nodiscard]] bool isHidden() const { return m_state.value(QLatin1StringView("hidden")).toBool(); }
    [[nodiscard]] bool isPaused() const { return m_state.value(QLatin1StringView("paused")).toBool(); }
    [[nodiscard]] bool isFocusMode() const { return m_state.value(QLatin1StringView("focus")).toBool(); }
    [[nodiscard]] bool launchesAtStartup() const { return m_state.value(QLatin1StringView("launchAtStartup")).toBool(); }
    [[nodiscard]] QVariantMap settings() const { return m_state.value(QLatin1StringView("settings")).toObject().toVariantMap(); }
    [[nodiscard]] QVariantMap defaults() const { return Settings().toJson().toVariantMap(); }
    [[nodiscard]] QVariantMap usage() const { return m_state.value(QLatin1StringView("usage")).toObject().toVariantMap(); }
    [[nodiscard]] QVariantMap capabilities() const { return m_state.value(QLatin1StringView("capabilities")).toObject().toVariantMap(); }
    [[nodiscard]] int monitors() const { return m_state.value(QLatin1StringView("monitors")).toInt(); }

    Q_INVOKABLE void startRuntime(); // Launches the companion process if it is not running.
    Q_INVOKABLE void command(const QString& name, const QVariantMap& arguments = {});
    Q_INVOKABLE void setSetting(const QString& key, const QVariant& value);

Q_SIGNALS:
    void connectedChanged();
    void stateChanged();
    void problem(const QString& title, const QString& message);
    void runtimeExited(); // The user chose to exit DeskBud entirely.

private:
    static constexpr int kReconnectMs = 400;

    void connectToRuntime();
    void receive(const QJsonObject& message);
    void disconnected();

    QString m_socketName;
    JsonChannel* m_channel = nullptr;
    QTimer m_retry;
    QTimer m_startTimeout;
    QJsonObject m_state;
    ActiveBudsModel m_buds;
    bool m_starting = false;
};

} // namespace deskbud
