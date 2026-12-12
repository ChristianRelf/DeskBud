#pragma once

#include "CharacterHandle.h"
#include "CompanionItem.h"
#include "rendering/RigRenderer.h"

#include <QColor>
#include <QtQml/qqmlregistration.h>

namespace deskbud {

// Shows a character at rest so its parts can be picked and moved.
class PartCanvas : public CompanionItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(deskbud::CharacterHandle character READ character WRITE setCharacter NOTIFY changed)
    Q_PROPERTY(QString selected MEMBER m_selected NOTIFY changed)
    Q_PROPERTY(QString partner MEMBER m_partner NOTIFY changed) // Edited together with the selection.
    Q_PROPERTY(QColor selectionColour MEMBER m_selectionColour NOTIFY changed)
    Q_PROPERTY(bool editable READ isEditable WRITE setEditable NOTIFY changed)
    Q_PROPERTY(bool fitArtwork MEMBER m_fitArtwork NOTIFY changed) // Fills the item, for thumbnails of single parts.
    Q_PROPERTY(qreal maximumScale MEMBER m_maximumScale NOTIFY changed) // Keeps small parts small when fitting.
public:
    explicit PartCanvas(QQuickItem* parent = nullptr);

    [[nodiscard]] CharacterHandle character() const { return m_character; }
    void setCharacter(const CharacterHandle& character);
    [[nodiscard]] bool isEditable() const { return m_editable; }
    void setEditable(bool editable);

Q_SIGNALS:
    void changed();
    void picked(const QString& part); // Empty when the background was clicked.
    void dragged(const QString& part, qreal dx, qreal dy); // In the part's parent space.
    void dragFinished();

protected:
    void geometryChange(const QRectF& now, const QRectF& before) override;
    void itemChange(ItemChange change, const ItemChangeData& data) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void hoverMoveEvent(QHoverEvent* event) override;
    void hoverLeaveEvent(QHoverEvent* event) override;

private:
    void rebuild();
    void build(const Affine& root, Vec2 ground);
    void markPart(const QString& part, float strength);
    [[nodiscard]] std::vector<Vec2> outlineOf(int node) const;
    [[nodiscard]] QString partAt(Vec2 point) const;
    [[nodiscard]] Vec2 toDevice(QPointF point) const;

    CharacterHandle m_character;
    RigRenderer m_renderer;
    Tessellator m_tessellator;
    Pose m_pose;
    QString m_selected;
    QString m_partner;
    QString m_hovered;
    QColor m_selectionColour;
    Vec2 m_lastPoint;
    float m_scale = 1.0f; // Device pixels per rig unit.
    bool m_dragging = false;
    bool m_editable = false;
    bool m_fitArtwork = false;
    qreal m_maximumScale = 2.2;
};

} // namespace deskbud
