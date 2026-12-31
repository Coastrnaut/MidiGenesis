#pragma once
// MG-522 MIDI recording. MidiRecorder captures the chosen MIDI input (MG-521) into the explicitly armed track:
// nothing is recorded unless a track is armed and Record is started; arming refuses missing and locked tracks. Stop
// leaves a pending take that is shown with a quantize preview (raw take and quantized copy, never applied by
// itself); Keep commits the raw or quantized notes as exactly one StudioDocument::apply step (one undo step; one
// workspace version in attached mode, where the workspace service checks locks and stale revisions again), and
// Discard drops it. Another song ends the arm and a running recording (MG-4499). The take is only appended (midi::recording::applyTake): existing and locked material stays
// byte-identical. Losing the input stops recording and keeps the captured notes pending for review.
#include <QObject>
#include <QString>
#include <functional>
#include <vector>

#include "document.h"
#include "midigenesis/midi/count_in.h"
#include "midigenesis/midi/recording.h"
#include "midigenesis/qt/midi_devices.h"

namespace mg::gui {

class MidiRecorder : public QObject {
    Q_OBJECT
public:
    MidiRecorder(StudioDocument* doc, qt::MidiInputService* input, QObject* parent = nullptr);
    // Explicit record arm (refusals: record.no_track, edit.locked). Disarming while recording stops the take first.
    bool arm(StableId track, QString* error = nullptr);
    void disarm();
    StableId armedTrack() const { return armed_; }
    bool armed() const { return armed_ != 0; }
    // Where a take starts on the song timeline (default: tick 0). MainWindow passes the transport position.
    void setStartTickProvider(std::function<Tick()> fn) { startTick_ = std::move(fn); }
    // Refusals: record.not_armed, record.no_input (no connected MIDI input), record.busy (a take is pending review
    // or recording), edit.locked / record.no_track (the armed track was locked or removed since arming).
    bool start(QString* error = nullptr);
    // MG-1573 count-in (session setting, never stored in the song; default off, no drums). With bars > 0, start()
    // hands the count-in plan to the click sink (MainWindow plays it on the MIDI output; false = not played, the
    // status says so), and the take starts after the count-in: notes begun during it are dropped. Stopping during the
    // count-in keeps nothing and calls the click stop.
    void setCountIn(const midi::countin::CountInSettings& settings) { countIn_ = settings; }
    const midi::countin::CountInSettings& countIn() const { return countIn_; }
    void setClickSink(std::function<bool(const Composition&)> play, std::function<void()> stopClick = {}) {
        clickPlay_ = std::move(play);
        clickStop_ = std::move(stopClick);
    }
    bool inCountIn() const { return recording() && input_->clockMs() < origin_; }
    std::int64_t countInMs() const { return countInMs_; }
    bool recording() const { return capture_.active(); }
    std::int64_t originMs() const { return origin_; }
    // Ends the take; returns false (and keeps nothing) when it captured no note.
    bool stop(QString* error = nullptr);
    QString armedTrackName() const;
    int ppq() const { return (hasPendingTake() ? takeFrom_.map : doc_->comp().timeMap).ppq(); }  // of the take that waits
    bool hasPendingTake() const { return !pending_.empty(); }
    const std::vector<Note>& pendingTake() const { return pending_; }
    QString takeTrackName() const { return takeFrom_.trackName; }  // MG-5279: the track the take was played for
    Tick pendingStartTick() const { return pendingStart_; }
    std::vector<Note> quantizedPreview(Tick grid, int strengthPercent) const;
    // One document step labelled "Record notes" (raw) or "Record notes (quantized)", into the track that was armed when the
    // recording started (MG-5279). Refusals, each of which leaves the take waiting: record.other_song, record.no_track, record.refused.
    bool keep(bool quantized, Tick grid, int strengthPercent, QString* error = nullptr);
    // MG-5279: whether the song shown is the take's and still has its very track; a track that only has its number doesn't count.
    bool takeTrackIsHere() const;
    // The way on when it isn't: the take is for the armed track from now on, with the same beats. Nothing is written before keep().
    bool useArmedTrack(QString* error = nullptr);
    void discard();
    QString statusText() const { return status_; }
    bool inputLost() const { return inputLost_; }  // the pending take ended because the MIDI input was lost

signals:
    void stateChanged();
    void songChangedUnderTake();  // while a take waits
    void armEnded(const QString& why);  // MG-4499: another song is shown

private:
    bool fail(const QString& code, const QString& message, QString* error);
    void onMessage(const midi::live::ShortMessage& m);
    void onInputState();
    void onOtherSong();
    StudioDocument* doc_;
    qt::MidiInputService* input_;
    std::function<Tick()> startTick_;
    StableId armed_ = 0;
    int armedSong_ = 0;  // MG-4499: shownSong() when it was armed
    struct Origin {  // MG-5279: the track and the song a recording is played for, noted when it starts
        StableId track = 0;
        QString trackName, title, file;
        int song = 0, mark = 0;
        TimeMap map;  // MG-4499: places the notes, whatever song is shown when the recording ends
    };
    Origin placeOf(const Track& t) const;
    bool songOfTakeIsHere() const;
    static QString nameOf(const Track& t);
    Origin takeFrom_;
    midi::recording::TakeCapture capture_;
    std::int64_t origin_ = 0;
    Tick takeStart_ = 0, pendingStart_ = 0;
    std::vector<Note> pending_;
    std::int64_t lastMs_ = 0;
    bool inputLost_ = false;
    QString status_;
    midi::countin::CountInSettings countIn_;
    std::function<bool(const Composition&)> clickPlay_;
    std::function<void()> clickStop_;
    std::int64_t countInMs_ = 0;
};

}  // namespace mg::gui
