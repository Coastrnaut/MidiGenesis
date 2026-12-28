#pragma once
// MG-520 piano key audition. KeyAuditioner plays one pitch through the active track's instrument (GM program,
// percussion channel for drums) and the selected instrument source via the shared transport (MG-512 single owner,
// instrument-preview owner, label "key audition"), and stops on release. Every other stop path also stops it: focus
// loss, hide, Escape, application deactivation, another transport owner and destruction. The rendered note is at
// most kMaxHoldSeconds long, so even a lost release cannot hold a note forever. Auditioning never edits the song.
// KeyAuditionStrip is a vertical keyboard strip that maps y to pitch exactly like the roll beside it: the legacy
// PianoRollWidget rows (top pitch, row height) or an MG-407 layered-roll viewport.
#include <QObject>
#include <QPointer>
#include <QString>
#include <QWidget>
#include <functional>
#include <optional>

#include "document.h"
#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/qt/transport.h"

namespace mg::gui {

class KeyAuditioner : public QObject {
    Q_OBJECT
public:
    static constexpr double kMaxHoldSeconds = 4.0;
    static constexpr const char* kLabel = "key audition";
    static constexpr int kVelocity = 96;  // default key velocity; callers may pass 1..127 (MG-421 roll bridge)
    using BackendFn = std::function<const exporter::SynthBackend*()>;
    using TrackFn = std::function<StableId()>;
    KeyAuditioner(StudioDocument* doc, qt::TransportService* transport, BackendFn backend, TrackFn activeTrack, QObject* parent = nullptr);
    ~KeyAuditioner() override;

    // One-note composition for `pitch` with the active track's program/channel/role (piano when there is none).
    static Composition noteComposition(const Composition& song, StableId track, int pitch, int velocity = kVelocity);
    // pitch 0..127, velocity clamped to 1..127; restarts when another key (or the same key at another velocity, or for
    // another track) is held. MG-4489: `track` names the track to sound; absent, the constructor's question answers it.
    bool press(int pitch, QString* error = nullptr, int velocity = kVelocity, std::optional<StableId> track = std::nullopt);
    void release();                                   // reason "release"
    void cancel(const QString& reason);               // focus_lost, hidden, escape, app_inactive, ...
    bool active() const { return active_; }
    int pitch() const { return pitch_; }
    int velocity() const { return velocity_; }
    QString lastStopReason() const { return lastStop_; }
    QString statusText() const { return status_; }

signals:
    void started(int pitch);
    void stopped(const QString& reason);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    bool owns() const;
    void finish(const QString& reason, bool stopTransport);
    StudioDocument* doc_;
    qt::TransportService* transport_;
    BackendFn backend_;
    TrackFn activeTrack_;
    bool active_ = false;
    int pitch_ = -1;
    int velocity_ = kVelocity;
    StableId track_ = 0;  // MG-4489: the track of the sounding key
    QString lastStop_, status_;
};

class KeyAuditionStrip : public QWidget {
    Q_OBJECT
public:
    explicit KeyAuditionStrip(KeyAuditioner* auditioner, QWidget* parent = nullptr);
    // MG-3309: destroyed while a key it pressed still sounds, the audition stops (reason "destroyed").
    ~KeyAuditionStrip() override;
    // Legacy piano roll rows: pitch = topPitch - floor(y / rowHeight).
    void setRowMapping(int topPitch, int rowHeight);
    // MG-407 layered roll: pitch = viewport.pitchAtY(y).
    void followViewport(const roll::Viewport& vp);
    int pitchAtY(int y) const;  // may be outside 0..127 (ignored by press)
    int yOfPitch(int pitch) const;  // top of the pitch row
    int focusedPitch() const { return focused_; }
    void setFocusedPitch(int pitch);
    static QString keyName(int pitch);  // e.g. "C4 (60)", "F#3 (54)"
    QSize sizeHint() const override { return {44, 400}; }
    QSize minimumSizeHint() const override { return {0, 0}; }
    // Below this width of its parent area the strip hides itself so the roll keeps its room.
    static constexpr int kAutoHideWidth = 160;

protected:
    bool event(QEvent* e) override;  // accepts ShortcutOverride for its keys while focused (Space is the Play shortcut)
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void keyReleaseEvent(QKeyEvent* e) override;
    void focusOutEvent(QFocusEvent* e) override;
    void hideEvent(QHideEvent* e) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void updateAccessible();
    QPointer<KeyAuditioner> auditioner_;  // MG-3309: may go first when the window closes
    int topPitch_ = 108, rowHeight_ = 8;
    std::optional<roll::Viewport> viewport_;
    int focused_ = 60;
    bool mouseDown_ = false, keyDown_ = false;
};

}  // namespace mg::gui
