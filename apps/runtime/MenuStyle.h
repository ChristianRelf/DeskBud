#pragma once

#include <QIcon>
#include <QMenu>

namespace deskbud {

// DeskBud's dark menu look, drawn at the scale of the monitor the menu opens on.
class MenuStyle {
public:
    explicit MenuStyle(qreal scale) : m_scale(scale) {}

    void apply(QMenu& menu) const;
    [[nodiscard]] QIcon icon(const QString& name) const;
    QMenu* addSubmenu(QMenu& parent, const QString& title, const QString& iconName = {}) const;
    void addHeader(QMenu& menu, const QString& title, const QString& detail) const;

private:
    qreal m_scale;
};

} // namespace deskbud
