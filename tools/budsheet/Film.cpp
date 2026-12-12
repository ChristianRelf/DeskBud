#include "Film.h"

#include "Rasteriser.h"
#include "entities/Companion.h"

#include <QDir>
#include <QPainter>
#include <QPainterPath>

#include <array>
#include <functional>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

constexpr int kStepsPerSecond = 60;
constexpr int kStepsPerFrame = 2;

// A cursor position at a moment; the cursor eases from one mark to the next.
struct Mark {
    double time;
    Vec2 position;
};

struct Cue {
    enum class Kind { Press, Release, DoubleClick, Sleep, FollowCursor, Stay };
    double time;
    Kind kind;
};

// Scenes are laid out on a small stage and filmed at `resolution` pixels per stage unit, so they come out 1080 pixels high.
struct Scene {
    QSize size;
    float resolution = 1.0f;
    float floor = 0.0f;
    float scale = 1.0f;
    float home = 0.0f;       // Where the Bud starts, in pixels from the left.
    double duration = 0.0;
    std::uint32_t seed = 1;
    std::vector<Mark> marks; // The first and last positions should match, so the loop is seamless.
    std::vector<Cue> cues;
    std::function<void(QPainter&)> background;
    bool sleeper = false;    // Adds a second Bud napping on the left.
};

Vec2 cursorAt(const std::vector<Mark>& marks, double time)
{
    if (time <= marks.front().time) return marks.front().position;
    for (std::size_t i = 1; i < marks.size(); ++i) {
        if (time > marks[i].time) continue;
        const double part = (time - marks[i - 1].time) / (marks[i].time - marks[i - 1].time);
        return lerp(marks[i - 1].position, marks[i].position, smoothstep(0.0f, 1.0f, static_cast<float>(part)));
    }
    return marks.back().position;
}

// --- Scenery --------------------------------------------------------------------------------------

QFont rounded(float pixels, QFont::Weight weight)
{
    QFont font(QStringList{u"Segoe UI"_s, u"Noto Sans"_s});
    font.setPixelSize(static_cast<int>(pixels));
    font.setWeight(weight);
    return font;
}

// Outlining heavy letters in their own colour rounds the corners off.
void drawWordmark(QPainter& painter, QPointF baseline, const QString& text, float pixels, const QColor& colour)
{
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    QFont font = rounded(pixels, QFont::Black);
    font.setLetterSpacing(QFont::PercentageSpacing, 104);
    path.addText(baseline, font, text);
    painter.setPen(QPen(colour, pixels * 0.035, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(colour);
    painter.drawPath(path);
}

void drawHill(QPainter& painter, QSize size, float left, float middle, float right, const QColor& top, const QColor& bottom)
{
    const float w = static_cast<float>(size.width()), h = static_cast<float>(size.height());
    QPainterPath path({0.0, left});
    path.cubicTo(w * 0.22, left - 70.0, w * 0.32, middle + 50.0, w * 0.52, middle);
    path.cubicTo(w * 0.72, middle - 50.0, w * 0.82, right + 40.0, w, right);
    path.lineTo(w, h);
    path.lineTo(0, h);
    QLinearGradient fill(0, std::min({left, middle, right}) - 30.0, 0, h);
    fill.setColorAt(0, top);
    fill.setColorAt(1, bottom);
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    painter.drawPath(path);
}

void drawDesktop(QPainter& painter)
{
    constexpr QSize size(1280, 720);
    QLinearGradient sky(0, 0, 0, size.height());
    sky.setColorAt(0, 0x5f66b5);
    sky.setColorAt(0.55, 0xa693d6);
    sky.setColorAt(1, 0xf0b3cb);
    painter.fillRect(QRect({}, size), sky);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 226, 232, 40));
    painter.drawEllipse(QPointF(735, 330), 190, 190);
    painter.setBrush(QColor(255, 232, 236, 150));
    painter.drawEllipse(QPointF(735, 330), 118, 118);
    drawHill(painter, size, 500, 515, 440, 0x9a8bd2, 0x8379c4);
    drawHill(painter, size, 600, 545, 555, 0x7a73c0, 0x615cab);
    drawHill(painter, size, 600, 635, 605, 0x5d59a8, 0x4a4790);

    // A window, so it reads as a desktop.
    const QRectF window(830, 110, 370, 290);
    for (int i = 10; i > 0; --i) {
        painter.setBrush(QColor(30, 24, 70, 6));
        painter.drawRoundedRect(window.adjusted(-i, -i + 8, i, i + 8), 14 + i, 14 + i);
    }
    painter.setBrush(QColor(0xf7f5fc));
    painter.drawRoundedRect(window, 14, 14);
    painter.setBrush(QColor(0xe4dff1));
    for (int i = 0; i < 3; ++i) painter.drawEllipse(QPointF(window.left() + 24 + i * 20, window.top() + 22), 6, 6);
    constexpr std::array lines{190, 268, 232, 120, 250, 170};
    for (std::size_t i = 0; i < lines.size(); ++i) {
        painter.setBrush(QColor(i == 0 ? 0xc3b8e2 : 0xe4dff1));
        painter.drawRoundedRect(QRectF(window.left() + 26, window.top() + 56 + static_cast<double>(i) * 35, lines[i], 12), 6, 6);
    }

    drawWordmark(painter, {70, 204}, u"DeskBud"_s, 134, 0xffffff);
    painter.setPen(QColor(255, 255, 255, 235));
    painter.setFont(rounded(29, QFont::DemiBold));
    painter.drawText(QPointF(76, 258), u"Small living companions for your desktop"_s);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0x2c2858));
    painter.drawRect(0, 672, size.width(), 48);
    constexpr std::array icons{0xffffff, 0xff9db4, 0x9fb4ff, 0xc3b8e2};
    for (std::size_t i = 0; i < icons.size(); ++i) {
        painter.setBrush(QColor(icons[i]));
        painter.drawRoundedRect(QRectF(553 + static_cast<double>(i) * 48, 683, 26, 26), 8, 8);
    }
}

std::function<void(QPainter&)> card(QSize size, float floor, QColor top, QColor bottom, QColor ground)
{
    return [=](QPainter& painter) {
        QLinearGradient fill(0, 0, 0, floor);
        fill.setColorAt(0, top);
        fill.setColorAt(1, bottom);
        painter.fillRect(QRect({}, size), fill);
        painter.fillRect(QRectF(0, floor, size.width(), size.height() - floor), ground);
    };
}

void drawCursor(QPainter& painter, Vec2 at, float scale)
{
    const QPolygonF arrow{{0, 0}, {0, 17}, {3.9, 13.4}, {6.6, 19.6}, {9.5, 18.3}, {6.9, 12.3}, {12.2, 12.1}};
    painter.save();
    painter.translate(at.x, at.y);
    painter.scale(scale, scale);
    painter.setPen(QPen(QColor(0x2a2432), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::white);
    painter.drawPolygon(arrow);
    painter.restore();
}

// Rounded, transparent corners, so the picture sits well on a light or dark page.
QImage withRoundCorners(const QImage& picture, double radius)
{
    QImage result(picture.size(), QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QBrush(picture));
    painter.drawRoundedRect(picture.rect(), radius, radius);
    return result;
}

// --- Scripts --------------------------------------------------------------------------------------

Scene hero()
{
    using enum Cue::Kind;
    Scene s{.size = {1280, 720}, .resolution = 1.5f, .floor = 672, .scale = 2.2f, .home = 560, .duration = 16.0, .seed = 3};
    s.sleeper = true;
    s.background = drawDesktop;
    s.marks = {{0.0, {430, 420}}, {0.9, {500, 506}}, {1.25, {622, 500}}, {1.6, {500, 500}}, {1.95, {624, 502}}, {2.3, {500, 500}}, {2.65, {622, 500}},
               {3.0, {545, 530}}, {3.4, {545, 530}}, {4.3, {600, 330}}, {4.75, {700, 350}}, {5.2, {540, 345}}, {5.85, {980, 200}},
               {7.0, {1000, 440}}, {8.4, {800, 530}}, {9.6, {377, 530}}, {12.0, {377, 530}}, {12.6, {592, 580}}, {13.0, {592, 580}}, {14.0, {430, 420}}};
    s.cues = {{3.2, Press}, {5.56, Release}, {6.0, FollowCursor}, {12.1, Stay}, {12.8, DoubleClick}};
    return s;
}

Scene tile(const QString& name)
{
    using enum Cue::Kind;
    Scene s{.size = {480, 360}, .resolution = 3.0f, .floor = 308, .scale = 1.65f, .home = 240};
    QColor top = 0x7c86d0, bottom = 0xb3a5e0, ground = 0x6660ad;
    const Vec2 away{400, 110};
    if (name == u"poke") {
        const Vec2 belly{284, 250};
        s.duration = 6.4;
        s.seed = 5;
        s.marks = {{0.0, away}, {0.7, belly}, {5.0, belly}, {5.8, away}};
        for (const double t : {0.8, 2.0, 3.0, 3.35, 3.7}) s.cues.insert(s.cues.end(), {{t, Press}, {t + 0.08, Release}});
    } else if (name == u"pet") {
        s.duration = 5.6;
        s.marks = {{0.0, away}, {0.7, {190, 172}}};
        for (int i = 0; i < 8; ++i) s.marks.push_back({1.05 + i * 0.36, {i % 2 ? 190.0f : 290.0f, 168}});
        s.marks.push_back({4.4, away});
    } else if (name == u"drag") {
        s.duration = 6.6;
        const Vec2 head{228, 190};
        s.marks = {{0.0, away}, {0.7, head}, {0.9, head}, {1.5, {240, 92}}, {2.0, {330, 92}}, {2.6, {150, 92}}, {3.2, {330, 92}}, {3.8, {228, 130}}, {4.7, {228, 182}}, {5.5, {228, 182}}, {6.2, away}};
        s.cues = {{0.8, Press}, {5.4, Release}};
    } else if (name == u"throw") {
        s.duration = 7.8;
        s.scale = 1.05f;
        s.home = 120;
        s.marks = {{0.0, {190, 120}}, {0.6, {116, 238}}, {0.85, {116, 238}}, {1.3, {90, 190}}, {1.75, {330, 60}}, {2.6, {390, 110}}, {3.4, {35, 200}}, {7.2, {35, 200}}, {7.8, {190, 120}}};
        s.cues = {{0.7, Press}, {1.54, Release}, {1.9, FollowCursor}, {7.2, Stay}};
    } else if (name == u"celebrate") {
        const Vec2 belly{284, 250};
        s.duration = 4.4;
        s.marks = {{0.0, away}, {0.7, belly}, {1.1, belly}, {1.7, away}};
        s.cues = {{0.85, DoubleClick}};
        s.scale = 1.4f;
        top = 0xd889ad, bottom = 0xf0b4c9, ground = 0xb0628c;
    } else if (name == u"sleep") {
        const Vec2 belly{262, 252};
        s.duration = 12.0;
        s.marks = {{0.0, {420, 60}}, {8.2, {420, 60}}, {8.9, belly}, {9.4, belly}, {10.2, {420, 60}}};
        s.cues = {{0.8, Sleep}, {9.0, Press}, {9.08, Release}};
        top = 0x2f2b5e, bottom = 0x5a5196, ground = 0x242048;
    } else {
        return {};
    }
    s.background = card(s.size, s.floor, top, bottom, ground);
    return s;
}

void drawBud(Companion& bud, QImage& image, Mesh& mesh)
{
    // Effects fade towards the edge of the Bud's own window, so draw relative to that window.
    const Vec2 origin = bud.centre() - Vec2{bud.extent(), bud.extent()} * 0.5f;
    const QPoint corner(static_cast<int>(std::floor(origin.x)), static_cast<int>(std::floor(origin.y)));
    mesh.clear();
    bud.render({static_cast<float>(corner.x()), static_cast<float>(corner.y())}, mesh);
    rasterise(mesh, image, corner);
}

} // namespace

bool renderFilm(const CharacterPtr& character, const QString& name, const QString& folder)
{
    const Scene scene = name == u"hero" ? hero() : tile(name);
    if (scene.duration <= 0.0 || !QDir().mkpath(folder)) return false;

    // Given free rein a Bud picks what to do by chance. Films need it to follow the cursor on cue, so that
    // is the only behaviour left. Nothing else shares this character yet.
    auto& behaviours = const_cast<CharacterDefinition&>(*character).behaviours;
    behaviours = {BehaviourRule{.id = u"visit"_s, .kind = BehaviourRule::Kind::FollowCursor, .durationMin = 20, .durationMax = 20, .speed = 150}};

    const float zoom = scene.resolution;
    QImage background(scene.size * zoom, QImage::Format_RGB32);
    {
        QPainter painter(&background);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(zoom, zoom);
        scene.background(painter);
    }

    const float width = static_cast<float>(scene.size.width());
    // The area is taller than the picture, so a thrown Bud does not hit an invisible ceiling.
    const DesktopSpace desktop({Monitor{u"stage"_s, {0, -5000, width * zoom, static_cast<float>(scene.size.height()) * zoom}, {0, -5000, width * zoom, scene.floor * zoom}, zoom, 60.0f, true}});
    Companion bud(character, {.relativeX = scene.home / width, .scale = scene.scale}, scene.seed);
    bud.placeOnFloor(desktop);
    Companion sleeper(character, {.relativeX = 0.14f, .scale = 1.4f}, 11);
    sleeper.placeOnFloor(desktop);

    const int steps = static_cast<int>(std::lround(scene.duration * kStepsPerSecond));
    const float dt = 1.0f / kStepsPerSecond;
    const Vec2 nowhere{-50000, -50000};
    bool following = false;
    double pressed = -10.0;
    Mesh mesh;
    // The first pass is a rehearsal. It leaves the Bud as the last frame does, so the second pass loops.
    for (int step = 0; step < steps * 2; ++step) {
        const double time = static_cast<double>(step) / kStepsPerSecond;
        const double local = static_cast<double>(step % steps) / kStepsPerSecond;
        const Vec2 mark = cursorAt(scene.marks, local);
        const Vec2 cursor = mark * zoom;
        World world{.desktop = desktop, .cursor = cursor, .time = time};
        for (const Cue& cue : scene.cues) {
            if (static_cast<int>(std::lround(cue.time * kStepsPerSecond)) != step % steps) continue;
            switch (cue.kind) {
            case Cue::Kind::Press: bud.pointerPressed(cursor, world); pressed = time; break;
            case Cue::Kind::Release: bud.pointerReleased(cursor, world); break;
            case Cue::Kind::DoubleClick: bud.doubleClicked(world); pressed = time; break;
            case Cue::Kind::Sleep: bud.sleep(); break;
            case Cue::Kind::FollowCursor: following = true; break;
            case Cue::Kind::Stay: following = false; break;
            }
        }
        world.autonomy = following;
        bud.pointerMoved(cursor, world);
        bud.update(dt, world);
        if (scene.sleeper) {
            sleeper.sleep();
            sleeper.update(dt, World{.desktop = desktop, .cursor = nowhere, .autonomy = false, .time = time});
        }
        if (step < steps || (step - steps) % kStepsPerFrame != 0) continue;

        QImage image = background.copy();
        if (scene.sleeper) drawBud(sleeper, image, mesh);
        drawBud(bud, image, mesh);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(zoom, zoom);
        if (const double age = (time - pressed) / 0.4; age < 1.0) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(0x6a, 0x5f, 0xb5, static_cast<int>(220 * (1.0 - age))), 3.5));
            painter.drawEllipse(QPointF(mark.x, mark.y), 8 + 22 * age, 8 + 22 * age);
        }
        drawCursor(painter, mark, 1.7f);
        painter.end();
        const int frame = (step - steps) / kStepsPerFrame;
        if (!withRoundCorners(image, 22 * zoom).save(QDir(folder).filePath(u"frame_%1.png"_s.arg(frame, 4, 10, u'0')))) return false;
    }
    return true;
}

QImage moodStrip(const CharacterDefinition& character)
{
    struct Entry {
        QString label, body, face;
        float time;
    };
    // The words match what the companion menu says about a Bud.
    const std::array entries{Entry{u"Content"_s, u"breathe"_s, {}, 0.0f},           Entry{u"Happy"_s, u"breathe"_s, u"faceHappy"_s, 0.0f},
                             Entry{u"Surprised"_s, u"breathe"_s, u"faceSurprised"_s, 0.0f}, Entry{u"Grumpy"_s, u"breathe"_s, u"faceAnnoyed"_s, 0.0f},
                             Entry{u"Tired"_s, u"breathe"_s, u"faceTired"_s, 1.0f},   Entry{u"Fast asleep"_s, u"sleep"_s, u"faceAsleep"_s, 0.0f}};
    constexpr int cell = 213, height = 216;
    constexpr float floor = 160, k = 1.4f, zoom = 2.0f;
    const QSize size(cell * static_cast<int>(entries.size()), height);
    QImage image(size * zoom, QImage::Format_RGB32);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(zoom, zoom);
    card(size, floor, 0x7c86d0, 0xb3a5e0, 0x6660ad)(painter);
    painter.setPen(Qt::white);
    painter.setFont(rounded(21, QFont::DemiBold));
    for (std::size_t i = 0; i < entries.size(); ++i)
        painter.drawText(QRect(static_cast<int>(i) * cell, static_cast<int>(floor) + 8, cell, height - static_cast<int>(floor) - 8), Qt::AlignCenter, entries[i].label);
    painter.end();

    RigRenderer renderer;
    Mesh mesh;
    Pose pose;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        pose.reset(character.rig.channels);
        for (const QString& name : {entries[i].body, entries[i].face}) {
            const auto clip = character.clips.find(name);
            if (clip == character.clips.end()) continue;
            for (const AnimationTrack& track : clip->second.tracks) pose.values[static_cast<std::size_t>(track.channel)] = track.sample(entries[i].time);
        }
        const Vec2 feet = Vec2{(static_cast<float>(i) + 0.5f) * cell, floor} * zoom;
        RigFrame frame{.root = Affine::translation(feet) * Affine::scaling(k * zoom, k * zoom), .ground = feet, .groundScale = k * zoom};
        mesh.clear();
        renderer.build(character.rig, pose, frame, mesh);
        rasterise(mesh, image, {0, 0});
    }
    return withRoundCorners(image, 22 * zoom);
}

} // namespace deskbud
