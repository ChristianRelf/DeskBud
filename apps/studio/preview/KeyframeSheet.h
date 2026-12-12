#pragma once

#include "AnimationEditor.h"

#include <QColor>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace deskbud {

// The timeline: a ruler, a row that sums up every key, a row of events and one row per track.
// The playhead is drawn by QML on top, so that playing does not repaint the keys.
class KeyframeSheet : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(deskbud::AnimationEditor* editor READ editor WRITE setEditor NOTIFY editorChanged)
    Q_PROPERTY(qreal pixelsPerSecond READ pixelsPerSecond WRITE setPixelsPerSecond NOTIFY viewChanged) // 0 fits the animation.
    Q_PROPERTY(qreal actualScale READ actualScale NOTIFY viewChanged)
    Q_PROPERTY(qreal contentX READ contentX WRITE setContentX NOTIFY viewChanged)
    Q_PROPERTY(qreal contentY MEMBER m_contentY NOTIFY viewChanged)
    Q_PROPERTY(qreal contentWidth READ contentWidth NOTIFY viewChanged)
    Q_PROPERTY(qreal margin READ margin CONSTANT)
    Q_PROPERTY(int rulerHeight MEMBER m_rulerHeight NOTIFY viewChanged)
    Q_PROPERTY(int rowHeight MEMBER m_rowHeight NOTIFY viewChanged)
    Q_PROPERTY(QColor textColour MEMBER m_text NOTIFY viewChanged)
    Q_PROPERTY(QColor lineColour MEMBER m_line NOTIFY viewChanged)
    Q_PROPERTY(QColor keyColour MEMBER m_key NOTIFY viewChanged)
    Q_PROPERTY(QColor accent MEMBER m_accent NOTIFY viewChanged)
    Q_PROPERTY(QColor eventColour MEMBER m_event NOTIFY viewChanged)
public:
    explicit KeyframeSheet(QQuickItem* parent = nullptr);

    [[nodiscard]] AnimationEditor* editor() const { return m_editor; }
    void setEditor(AnimationEditor* editor);
    [[nodiscard]] qreal pixelsPerSecond() const { return m_pixelsPerSecond; }
    void setPixelsPerSecond(qreal value);
    [[nodiscard]] qreal actualScale() const;
    [[nodiscard]] qreal contentX() const { return m_contentX; }
    void setContentX(qreal x);
    [[nodiscard]] qreal contentWidth() const;
    [[nodiscard]] qreal margin() const { return kMargin; }

    Q_INVOKABLE [[nodiscard]] qreal xOf(qreal time) const { return kMargin + time * actualScale() - m_contentX; }
    Q_INVOKABLE void zoom(qreal factor, qreal around); // Keeps the moment under `around` in place.

    void paint(QPainter* painter) override;

Q_SIGNALS:
    void editorChanged();
    void viewChanged();
    void rowsScrolled(qreal pixels); // The wheel asks whoever owns the rows to scroll.

protected:
    void geometryChange(const QRectF& now, const QRectF& before) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseUngrabEvent() override;
    void hoverMoveEvent(QHoverEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    enum class Drag { None, Playhead, Keys, Event, Box };
    enum Row { SummaryRow, EventRow, FirstTrackRow };
    static constexpr qreal kMargin = 14.0; // Room for a key at the very start.

    [[nodiscard]] qreal timeAt(qreal x) const { return (x - kMargin + m_contentX) / actualScale(); }
    [[nodiscard]] int rowAt(qreal y) const; // -1 for the ruler.
    [[nodiscard]] qreal middleOf(int row) const;
    // Keys under a point: one, or everything at that time in the summary row.
    [[nodiscard]] std::vector<AnimationEditor::KeyRef> keysAt(QPointF point) const;
    [[nodiscard]] int eventAt(QPointF point) const;
    void scrub(qreal x);

    void paintGrid(QPainter& painter) const;
    void paintTracks(QPainter& painter) const;
    void paintRuler(QPainter& painter) const;
    void paintKey(QPainter& painter, qreal x, qreal y, bool selected, qreal size) const;

    QPointer<AnimationEditor> m_editor;
    qreal m_pixelsPerSecond = 0.0;
    qreal m_contentX = 0.0;
    qreal m_contentY = 0.0;
    int m_rulerHeight = 26;
    int m_rowHeight = 26;
    QColor m_text, m_line, m_key, m_accent, m_event;

    Drag m_drag = Drag::None;
    QPointF m_pressed;
    QPointF m_pointer;
    qreal m_grabbedTime = 0.0;
    bool m_moved = false;
    std::vector<AnimationEditor::KeyRef> m_clicked; // Selected alone if the press turns out to be a click.
};

} // namespace deskbud
