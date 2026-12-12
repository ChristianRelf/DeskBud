#pragma once

#include "CharacterHandle.h"
#include "CompanionItem.h"
#include "entities/Companion.h"

#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <memory>

namespace deskbud {

// A small stage with a living Bud on it, simulated and drawn exactly as on the desktop.
class BudPreview : public CompanionItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(deskbud::CharacterHandle character READ character WRITE setCharacter NOTIFY characterChanged)
    Q_PROPERTY(qreal zoom MEMBER m_zoom NOTIFY stageChanged)               // Item units per rig unit; 0 fits the stage.
    Q_PROPERTY(qreal floorMargin MEMBER m_floorMargin NOTIFY stageChanged) // Space below the feet.
    Q_PROPERTY(bool autonomy MEMBER m_autonomy NOTIFY stageChanged)        // Wanders and acts on its own.
    Q_PROPERTY(bool asleep READ isAsleep WRITE setAsleep NOTIFY stageChanged)
    Q_PROPERTY(bool interactive READ isInteractive WRITE setInteractive NOTIFY stageChanged)
public:
    explicit BudPreview(QQuickItem* parent = nullptr);
    ~BudPreview() override;

    [[nodiscard]] CharacterHandle character() const { return m_character; }
    void setCharacter(const CharacterHandle& character);
    [[nodiscard]] bool isAsleep() const { return m_asleep; }
    void setAsleep(bool asleep);
    [[nodiscard]] bool isInteractive() const { return m_interactive; }
    void setInteractive(bool interactive);

    Q_INVOKABLE void perform(const QString& action);
    Q_INVOKABLE void performClip(const QString& clip); // One particular animation.
    Q_INVOKABLE void drop(); // Falls in from the top of the stage.

Q_SIGNALS:
    void characterChanged();
    void stageChanged();

protected:
    void geometryChange(const QRectF& now, const QRectF& before) override;
    void itemChange(ItemChange change, const ItemChangeData& data) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseUngrabEvent() override;
    void hoverMoveEvent(QHoverEvent* event) override;

private:
    void layoutStage();
    void tick();
    [[nodiscard]] World world() const;
    [[nodiscard]] Vec2 toStage(QPointF point) const;

    CharacterHandle m_character;
    std::unique_ptr<Companion> m_companion;
    DesktopSpace m_stage;
    QTimer m_timer;
    float m_stageWidth = 0.0f; // Device pixels
    bool m_placed = false; // Has been put on the stage.
    double m_last = 0.0;
    qreal m_zoom = 0.0;
    qreal m_floorMargin = 14.0;
    bool m_asleep = false;
    bool m_autonomy = false;
    bool m_interactive = false;
};

} // namespace deskbud
