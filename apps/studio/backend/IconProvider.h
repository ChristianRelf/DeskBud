#pragma once

#include <QQuickImageProvider>

namespace deskbud {

// Serves the line icons in any colour: "image://icon/settings/a78bfa".
class IconProvider : public QQuickImageProvider {
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Image) { }
    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;
};

} // namespace deskbud
