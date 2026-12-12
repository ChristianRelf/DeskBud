#include "MenuStyle.h"

#include <QLabel>
#include <QPainter>
#include <QSvgRenderer>
#include <QWidgetAction>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

// Sizes are in pixels at 100% and scaled when the sheet is built.
constexpr auto kSheet = R"(
QMenu { background: #1d1f23; border: 1px solid #303238; border-radius: @10px; padding: @6px; color: #f5f5f7;
        font-family: "Inter", "Segoe UI Variable Text", "Segoe UI", "Noto Sans"; font-size: @13px; }
QMenu::item { padding: @7px @28px @7px @8px; border-radius: @6px; margin: 1px 0; }
QMenu::item:selected { background: #2d2f36; }
QMenu::item:disabled { color: #6b6e77; }
QMenu::icon { padding-left: @8px; }
QMenu::separator { height: 1px; background: #303238; margin: @5px @8px; }
QMenu::indicator { width: @16px; height: @16px; margin-left: @8px; }
QMenu::indicator:checked { image: url(:/icons/check.svg); }
QMenu::right-arrow { width: @7px; height: @7px; margin-right: @8px; }
)"_L1;

} // namespace

void MenuStyle::apply(QMenu& menu) const
{
    QString sheet = kSheet;
    // "@10px" becomes the scaled pixel size.
    for (qsizetype at = sheet.indexOf(u'@'); at >= 0; at = sheet.indexOf(u'@', at)) {
        const qsizetype end = sheet.indexOf("px"_L1, at);
        const int size = std::max(1, qRound(QStringView(sheet).mid(at + 1, end - at - 1).toInt() * m_scale));
        sheet.replace(at, end - at, QString::number(size));
    }
    menu.setWindowFlags(menu.windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    menu.setAttribute(Qt::WA_TranslucentBackground);
    menu.setStyleSheet(sheet);
}

QIcon MenuStyle::icon(const QString& name) const
{
    const int size = qRound(16 * m_scale);
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    QSvgRenderer(u":/icons/%1.svg"_s.arg(name)).render(&painter);
    painter.end();
    QIcon icon(pixmap);
    icon.addPixmap(pixmap, QIcon::Active); // Keeps Qt from tinting it on hover.
    return icon;
}

QMenu* MenuStyle::addSubmenu(QMenu& parent, const QString& title, const QString& iconName) const
{
    QMenu* menu = parent.addMenu(title);
    if (!iconName.isEmpty()) menu->setIcon(icon(iconName));
    apply(*menu);
    return menu;
}

void MenuStyle::addHeader(QMenu& menu, const QString& title, const QString& detail) const
{
    auto* label = new QLabel(u"<span style='color:#f5f5f7;font-weight:600'>%1</span><br><span style='color:#989ba4'>%2</span>"_s
                                 .arg(title.toHtmlEscaped(), detail.toHtmlEscaped()));
    label->setStyleSheet(u"QLabel { padding: %1px %2px; font-size: %3px; background: transparent; }"_s
                             .arg(qRound(6 * m_scale)).arg(qRound(8 * m_scale)).arg(qRound(13 * m_scale)));
    auto* action = new QWidgetAction(&menu);
    action->setDefaultWidget(label);
    action->setEnabled(false);
    menu.addAction(action);
    menu.addSeparator();
}

} // namespace deskbud
