// Renders a character's animations to a contact sheet, so artwork and timing can be reviewed
// without running the desktop companion.
//
//   budsheet <character folder> <output.png> clips [clip...]
//   budsheet <character folder> <output.png> drag        (scripted pick-up, swing, throw and landing)

#include "assets/CharacterLoader.h"
#include "entities/Companion.h"

#include <QGuiApplication>
#include <QImage>
#include <QPainter>

#include <cstdio>

using namespace deskbud;
using namespace Qt::StringLiterals;

namespace {

// Minimal software rasteriser for the engine's triangle meshes.
void rasterise(const Mesh& mesh, QImage& image, QPoint offset)
{
    const auto edge = [](Vec2 a, Vec2 b, Vec2 p) { return cross(b - a, p - a); };
    const auto ownsEdge = [](Vec2 a, Vec2 b) { return (a.y == b.y && b.x > a.x) || b.y < a.y; }; // Top-left rule
    for (std::size_t i = 0; i + 2 < mesh.vertices.size(); i += 3) {
        const Vertex* v[3] = {&mesh.vertices[i], &mesh.vertices[i + 1], &mesh.vertices[i + 2]};
        Vec2 p[3];
        for (int k = 0; k < 3; ++k) p[k] = {v[k]->x + static_cast<float>(offset.x()), v[k]->y + static_cast<float>(offset.y())};
        float area = edge(p[0], p[1], p[2]);
        if (std::abs(area) < 1e-6f) continue;
        if (area < 0.0f) { std::swap(p[1], p[2]); std::swap(v[1], v[2]); area = -area; }
        const int x0 = std::max(0, static_cast<int>(std::floor(std::min({p[0].x, p[1].x, p[2].x}))));
        const int x1 = std::min(image.width() - 1, static_cast<int>(std::ceil(std::max({p[0].x, p[1].x, p[2].x}))));
        const int y0 = std::max(0, static_cast<int>(std::floor(std::min({p[0].y, p[1].y, p[2].y}))));
        const int y1 = std::min(image.height() - 1, static_cast<int>(std::ceil(std::max({p[0].y, p[1].y, p[2].y}))));
        for (int y = y0; y <= y1; ++y) {
            auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
            for (int x = x0; x <= x1; ++x) {
                const Vec2 c{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};
                const float w0 = edge(p[1], p[2], c), w1 = edge(p[2], p[0], c), w2 = edge(p[0], p[1], c);
                if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                if ((w0 == 0 && !ownsEdge(p[1], p[2])) || (w1 == 0 && !ownsEdge(p[2], p[0])) || (w2 == 0 && !ownsEdge(p[0], p[1]))) continue;
                const auto mix = [&](auto channel) { return (w0 * channel(*v[0]) + w1 * channel(*v[1]) + w2 * channel(*v[2])) / area; };
                const float a = mix([](const Vertex& q) { return static_cast<float>(q.a); });
                const float keep = 1.0f - a / 255.0f;
                const auto blend = [&](int under, auto channel) { return std::min(255, static_cast<int>(static_cast<float>(under) * keep + mix(channel) + 0.5f)); };
                const QRgb d = line[x];
                line[x] = qRgb(blend(qRed(d), [](const Vertex& q) { return static_cast<float>(q.r); }),
                               blend(qGreen(d), [](const Vertex& q) { return static_cast<float>(q.g); }),
                               blend(qBlue(d), [](const Vertex& q) { return static_cast<float>(q.b); }));
            }
        }
    }
}

int exitWith(const QString& message)
{
    std::fprintf(stderr, "%s\n", qUtf8Printable(message));
    return 1;
}

QImage clipSheet(const CharacterDefinition& character, const QStringList& names)
{
    constexpr int columns = 10, cell = 190, label = 18;
    QImage sheet(columns * cell, static_cast<int>(names.size()) * (cell + label), QImage::Format_RGB32);
    sheet.fill(QColor(0x8f, 0xa6, 0xc4));
    RigRenderer renderer;
    Mesh mesh;
    Pose pose;
    for (int row = 0; row < names.size(); ++row) {
        const auto clip = character.clips.find(names[row]);
        if (clip == character.clips.end()) continue;
        for (int column = 0; column < columns; ++column) {
            const float t = clip->second.duration * static_cast<float>(column) / static_cast<float>(clip->second.loop ? columns : columns - 1);
            pose.reset(character.rig.channels);
            for (const AnimationTrack& track : clip->second.tracks) pose.values[static_cast<std::size_t>(track.channel)] = track.sample(t);
            RigFrame frame;
            const float k = 1.25f;
            frame.root = Affine::translation({cell * 0.5f, cell * 0.86f}) * Affine::scaling(k, k);
            frame.ground = {cell * 0.5f, cell * 0.86f};
            frame.groundScale = k;
            mesh.clear();
            renderer.build(character.rig, pose, frame, mesh);
            rasterise(mesh, sheet, {column * cell, row * (cell + label) + label});
        }
        QPainter painter(&sheet);
        painter.setPen(Qt::black);
        painter.drawText(6, row * (cell + label) + 14, names[row]);
    }
    return sheet;
}

QImage dragSheet(const CharacterPtr& character)
{
    constexpr int columns = 12, rows = 7, cell = 200;
    QImage sheet(columns * cell, rows * cell, QImage::Format_RGB32);
    sheet.fill(QColor(0x8f, 0xa6, 0xc4));
    const DesktopSpace desktop({Monitor{u"test"_s, {0, 0, 1920, 1080}, {0, 0, 1920, 1040}, 1.0f, 60.0f, true}});
    Companion bud(character, {}, 7);
    bud.placeOnFloor(desktop);

    Mesh mesh;
    Vec2 cursor{960, 980};
    QPainter painter(&sheet);
    int shot = 0;
    for (int frame = 0; shot < columns * rows; ++frame) {
        const double time = frame / 60.0;
        World world{desktop, cursor, {}, false, true, true, time};
        // Pick up by the head, lift, swing left and right, then throw.
        if (frame == 60) bud.pointerPressed(cursor, world);
        if (frame > 60 && frame <= 100) cursor.y -= 12.0f;
        if (frame > 110 && frame < 250) cursor.x = 960.0f + 160.0f * std::sin(static_cast<float>(frame - 110) * 0.09f);
        if (frame >= 250 && frame < 262) cursor += {26.0f, -9.0f};
        if (frame > 60 && frame < 262) bud.pointerMoved(cursor, world);
        if (frame == 262) bud.pointerReleased(cursor, world);
        bud.update(1.0f / 60.0f, world);
        if (frame < 56 || frame % 5 != 0) continue;
        mesh.clear();
        const Vec2 origin = bud.centre() - Vec2{cell * 0.5f, cell * 0.5f};
        bud.render(origin, mesh);
        // Cells are drawn one at a time, so overflow from a neighbour is expected for extreme poses.
        const QPoint corner((shot % columns) * cell, (shot / columns) * cell);
        rasterise(mesh, sheet, corner);
        painter.setPen(Qt::black);
        painter.drawText(corner + QPoint(6, 14), u"%1  a%2"_s.arg(frame).arg(degrees(bud.body().state().angle), 0, 'f', 0));
        ++shot;
    }
    return sheet;
}

} // namespace

int main(int argc, char** argv)
{
#ifndef Q_OS_WIN
    qputenv("QT_QPA_PLATFORM", "offscreen");
#endif
    QGuiApplication app(argc, argv);
    const QStringList arguments = app.arguments();
    if (arguments.size() < 4) return exitWith(u"usage: budsheet <character folder> <output.png> clips [clip...] | drag"_s);
    const auto character = loadCharacter(arguments[1]);
    if (!character) return exitWith(character.error().message);

    QImage sheet;
    if (arguments[3] == u"drag") {
        sheet = dragSheet(*character);
    } else if (arguments[3] == u"clips") {
        QStringList names = arguments.mid(4);
        if (names.isEmpty())
            for (const auto& [name, clip] : (*character)->clips) names.append(name);
        sheet = clipSheet(**character, names);
    } else {
        return exitWith(u"unknown mode '%1'"_s.arg(arguments[3]));
    }
    return sheet.save(arguments[2]) ? 0 : exitWith(u"could not write "_s + arguments[2]);
}
