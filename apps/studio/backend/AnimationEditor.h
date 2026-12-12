#pragma once

#include "CharacterEditor.h"
#include "ClipEdits.h"

namespace deskbud {

// Edits one animation of the character that is open in the CharacterEditor. Changes go through that
// editor, so both share one history, one preview and one Save.
class AnimationEditor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList clips READ clips NOTIFY clipsChanged) // { clip, label, note, duration, loop, heading }
    Q_PROPERTY(QString clip READ clip WRITE openClip NOTIFY clipChanged)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY contentChanged)
    Q_PROPERTY(qreal duration READ duration NOTIFY contentChanged)
    Q_PROPERTY(qreal frameLength READ frameLength NOTIFY contentChanged)

    Q_PROPERTY(qreal time READ time WRITE setTime NOTIFY timeChanged)
    Q_PROPERTY(bool playing READ isPlaying WRITE setPlaying NOTIFY playingChanged)
    Q_PROPERTY(qreal speed MEMBER m_speed NOTIFY optionsChanged)
    Q_PROPERTY(bool repeat MEMBER m_repeat NOTIFY optionsChanged)
    Q_PROPERTY(bool autoKey MEMBER m_autoKey NOTIFY optionsChanged)   // Off: a change moves the whole track.
    Q_PROPERTY(bool mirrored MEMBER m_mirrored NOTIFY optionsChanged) // The part on the other side follows.

    Q_PROPERTY(QVariantList rows READ rows NOTIFY rowsChanged) // { track, part, label }
    Q_PROPERTY(QVariantList controls READ controls NOTIFY controlsChanged) // What can be animated on the selected part.
    Q_PROPERTY(QVariantMap values READ values NOTIFY poseChanged) // Per track of the selected part, at the playhead.
    Q_PROPERTY(QVariantMap keyed READ keyed NOTIFY poseChanged)   // 0 not animated, 1 animated, 2 has a key here.
    Q_PROPERTY(QVariantMap selection READ selection NOTIFY selectionChanged)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)

    Q_PROPERTY(QVariantList events READ events NOTIFY contentChanged) // { time, kind, amount }
    Q_PROPERTY(int selectedEvent READ selectedEvent WRITE selectEvent NOTIFY selectionChanged)

    Q_PROPERTY(QVariantList uses READ uses NOTIFY contentChanged) // { slot, label, others }
    Q_PROPERTY(QVariantList otherUses READ otherUses NOTIFY contentChanged) // { value, label }
    Q_PROPERTY(bool inMenu READ isInMenu NOTIFY contentChanged)
    Q_PROPERTY(bool spontaneous READ isSpontaneous NOTIFY contentChanged)
public:
    struct Track {
        QString name;
        clip_edits::Keys keys;
    };
    struct KeyRef {
        QString track;
        double time = 0.0;
    };

    explicit AnimationEditor(CharacterEditor& editor, QObject* parent = nullptr);

    // Whole animations
    Q_INVOKABLE void create(const QString& name);
    Q_INVOKABLE void duplicate();
    Q_INVOKABLE void rename(const QString& name);
    Q_INVOKABLE void remove();
    Q_INVOKABLE void set(const QString& key, const QVariant& value);
    Q_INVOKABLE void reverse();
    Q_INVOKABLE void mirror();
    Q_INVOKABLE void retime(qreal factor);
    Q_INVOKABLE void makeSeamless();
    // Adds animations from a pack, leaving out what this character has no part for.
    int add(const CharacterFiles& pack);
    [[nodiscard]] CharacterFiles packed() const; // This animation as a pack of its own.

    // Playback
    Q_INVOKABLE void advance(qreal seconds);
    Q_INVOKABLE void step(int frames);
    Q_INVOKABLE void jumpToKey(int direction);
    [[nodiscard]] double snapped(double time) const;

    // Posing the selected part
    Q_INVOKABLE void setValue(const QString& track, qreal value);
    Q_INVOKABLE void toggleKey(const QString& track);
    Q_INVOKABLE void keyPart(); // Holds the selected part as it is now.
    Q_INVOKABLE void movePart(qreal dx, qreal dy);
    Q_INVOKABLE void turnPart(qreal degrees);
    Q_INVOKABLE void sizePart(qreal factor);
    Q_INVOKABLE void endGesture();

    // Keys
    [[nodiscard]] const std::vector<Track>& tracks() const { return m_tracks; }
    [[nodiscard]] bool isSelected(const QString& track, double time) const;
    void selectKeys(const std::vector<KeyRef>& keys, bool add);
    void deselectKey(const KeyRef& key);
    void addKeyAt(const QString& track, double time);
    void beginMove();
    void moveKeys(double delta); // Measured from where they were at beginMove().
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void removeSelected(); // Keys, or the selected event.
    Q_INVOKABLE void removeTrack(const QString& track);
    Q_INVOKABLE void copy();
    Q_INVOKABLE void paste();
    Q_INVOKABLE void setSelectedValue(qreal value);
    Q_INVOKABLE void setSelectedEasing(const QString& name);
    Q_INVOKABLE void setSelectedBezier(const QVariantList& points); // x1, y1, x2, y2.

    // Events
    Q_INVOKABLE void addEvent(const QString& kind);
    Q_INVOKABLE void setEvent(const QString& kind, qreal amount);
    void moveEvent(double time);

    // When it plays
    Q_INVOKABLE void assign(const QString& slot, bool exclusive);
    Q_INVOKABLE void unassign(const QString& slot);
    Q_INVOKABLE void setInMenu(bool on);
    Q_INVOKABLE void setSpontaneous(bool on);

    [[nodiscard]] QVariantList clips() const { return m_clips; }
    [[nodiscard]] QString clip() const { return m_clip; }
    void openClip(const QString& clip);
    [[nodiscard]] QVariantMap settings() const;
    [[nodiscard]] double duration() const;
    [[nodiscard]] double frameLength() const;
    [[nodiscard]] double time() const { return m_time; }
    void setTime(double time);
    [[nodiscard]] bool isPlaying() const { return m_playing; }
    void setPlaying(bool playing);
    [[nodiscard]] QVariantList rows() const { return m_rows; }
    [[nodiscard]] QVariantList controls() const { return m_controls; }
    [[nodiscard]] QVariantMap values() const;
    [[nodiscard]] QVariantMap keyed() const;
    [[nodiscard]] QVariantMap selection() const;
    [[nodiscard]] bool canPaste() const { return !m_clipboard.empty(); }
    [[nodiscard]] QVariantList events() const;
    [[nodiscard]] int selectedEvent() const { return m_selectedEvent; }
    void selectEvent(int index);
    [[nodiscard]] QVariantList uses() const;
    [[nodiscard]] QVariantList otherUses() const;
    [[nodiscard]] bool isInMenu() const;
    [[nodiscard]] bool isSpontaneous() const;

Q_SIGNALS:
    void clipsChanged();
    void clipChanged();
    void contentChanged();
    void timeChanged();
    void playingChanged();
    void optionsChanged();
    void rowsChanged();
    void controlsChanged();
    void poseChanged();
    void selectionChanged();
    void clipboardChanged();

private:
    struct CopiedKey {
        QString track;
        clip_edits::Key key; // Its time counts from the first copied key.
    };

    void refresh();
    void refreshClips();
    void refreshControls();
    [[nodiscard]] QJsonObject clipJson() const;
    [[nodiscard]] static QString documentOf(const CharacterFiles& files, const QString& clip);
    [[nodiscard]] const AnimationClip* loadedClip() const;
    [[nodiscard]] double valueOf(const QString& track) const;
    [[nodiscard]] const Track* findTrack(const QString& name) const;

    bool editClip(const QString& label, const QString& gesture, const std::function<void(QJsonObject&)>& change);
    bool editTracks(const QString& label, const QString& gesture, const std::function<void(QJsonObject& tracks)>& change);
    void editSelected(const QString& label, const QString& gesture, const std::function<void(clip_edits::Keys&, std::size_t)>& change);
    void addClip(const QString& label, const QString& name, const QJsonObject& clip);
    void applyValue(QJsonObject& tracks, const QString& track, double value) const;
    // Changes the selected part, and its counterpart when mirroring.
    void pose(const QString& label, const QString& gesture, const std::vector<std::pair<QString, double>>& values);

    CharacterEditor& m_editor;
    CharacterFiles m_seen; // What refresh() last looked at.
    QVariantList m_clips;
    QString m_clip;
    std::vector<Track> m_tracks;
    QVariantList m_rows;
    QVariantList m_controls;
    QString m_controlsFor;

    double m_time = 0.0;
    bool m_playing = false;
    qreal m_speed = 1.0;
    bool m_repeat = true;
    bool m_autoKey = true;
    bool m_mirrored = false;

    std::vector<KeyRef> m_selection;
    int m_selectedEvent = -1;
    std::vector<KeyRef> m_moving; // The selection, and the animation, as they were at beginMove().
    QJsonObject m_beforeMove;
    std::vector<CopiedKey> m_clipboard;
};

} // namespace deskbud
