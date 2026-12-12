#include "IconProvider.h"

#include "core/Log.h"

#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

namespace deskbud {

using namespace Qt::StringLiterals;

QImage IconProvider::requestImage(const QString& id, QSize* size, const QSize& requestedSize)
{
    const QSize actual = requestedSize.isValid() && !requestedSize.isEmpty() ? requestedSize : QSize(24, 24);
    if (size) *size = actual;
    QImage image(actual, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QFile file(u":/icons/%1.svg"_s.arg(id.section(u'/', 0, 0)));
    if (!file.open(QIODevice::ReadOnly)) {
        qCWarning(lcAssets).noquote() << "There is no icon called" << id;
        return image;
    }
    QByteArray svg = file.readAll();
    if (const QString colour = id.section(u'/', 1); !colour.isEmpty()) svg.replace("#989ba4", "#" + colour.toLatin1());
    QPainter painter(&image);
    QSvgRenderer renderer(svg);
    renderer.setAspectRatioMode(Qt::KeepAspectRatio);
    renderer.render(&painter);
    return image;
}

} // namespace deskbud
