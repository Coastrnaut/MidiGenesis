#include "midi_recorder.h"

#include <QTimer>
#include <algorithm>

namespace mg::gui {

namespace {
const Track* findTrack(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}
}  // namespace

MidiRecorder::MidiRecorder(StudioDocument* doc, qt::MidiInputService* input, QObject* parent)
    : QObject(parent), doc_(doc), input_(input) {
    connect(input_, &qt::MidiInputService::messageReceived, this, &MidiRecorder::onMessage);
    connect(input_, &qt::MidiInputService::stateChanged, this, &MidiRecorder::onInputState);
    connect(doc_, &StudioDocument::changed, this, [this] {
        if (doc_->loadingSong()) return;  // MG-4499: songLoaded or projectOpened follows
        if (armed_ && doc_->shownSong() != armedSong_) return onOtherSong();  // another branch says only changed()
        // An edit of the tempo while recording counts; the tempo of another song doesn't.
        if (recording() && doc_->shownSong() == takeFrom_.song) takeFrom_.map = doc_->comp().timeMap;
        // The armed track was deleted: the arm is cleared (a pending take stays; Keep then reports record.no_track).
        if (armed_ && !findTrack(doc_->comp(), armed_)) {
            if (recording()) stop();
            armed_ = 0;
            input_->setReconnectSameName(false);  // MG-1434: reconnect only while armed
            status_ = tr("Record arm cleared: the armed track no longer exists.");
            emit stateChanged();
        }
        if (hasPendingTake()) emit songChangedUnderTake();
    });
    connect(doc_, &StudioDocument::songLoaded, this, &MidiRecorder::onOtherSong);
    connect(doc_, &StudioDocument::projectOpened, this, &MidiRecorder::onOtherSong);
}

// MG-4499: another song is shown, on whatever way. Its tracks have the same numbers, but nobody armed one of them.
void MidiRecorder::onOtherSong() {
    if (armed_) {
        const bool stopped = recording();
        if (stopped) stop();
        armed_ = 0;
        input_->setReconnectSameName(false);
        const int notes = int(pending_.size());
        status_ = stopped && hasPendingTake()
                      ? (notes == 1 ? tr("Recording stopped: another song is shown. 1 note waits for the song %1.").arg(takeFrom_.title)
                                    : tr("Recording stopped: another song is shown. %1 notes wait for the song %2.").arg(notes).arg(takeFrom_.title))
                      : tr("Record arm ended: another song is shown. Arm a track of this song to record.");
        emit stateChanged();
        emit armEnded(status_);
    }
    if (hasPendingTake()) emit songChangedUnderTake();
}

bool MidiRecorder::fail(const QString& code, const QString& message, QString* error) {
    Q_UNUSED(code);
    status_ = message;
    if (error) *error = message;
    emit stateChanged();
    return false;
}

QString MidiRecorder::nameOf(const Track& t) { return QString::fromStdString(t.name.empty() ? std::string("track") : t.name); }

QString MidiRecorder::armedTrackName() const {
    const Track* t = armed_ ? findTrack(doc_->comp(), armed_) : nullptr;
    return t ? nameOf(*t) : QString();
}

MidiRecorder::Origin MidiRecorder::placeOf(const Track& t) const {
    const QString title = QString::fromStdString(doc_->comp().title);
    return {t.id, nameOf(t), title.isEmpty() ? tr("Untitled") : title, doc_->path(), doc_->shownSong(), doc_->trackMark(t.id), doc_->comp().timeMap};
}

bool MidiRecorder::songOfTakeIsHere() const {
    return doc_->shownSong() == takeFrom_.song || (!takeFrom_.file.isEmpty() && doc_->path() == takeFrom_.file);
}

bool MidiRecorder::takeTrackIsHere() const { return songOfTakeIsHere() && takeFrom_.mark != 0 && doc_->trackMark(takeFrom_.track) == takeFrom_.mark; }

bool MidiRecorder::useArmedTrack(QString* error) {
    const Track* t = armed_ ? findTrack(doc_->comp(), armed_) : nullptr;
    if (!t) return fail("record.not_armed", tr("Arm a track first (Transport > Record arm active track)."), error);
    if (t->locked) return fail("edit.locked", tr("The armed track is locked: unlock it to record into it."), error);
    const Origin to = placeOf(*t);
    const auto sameBeat = [&](Tick x) { return x * to.map.ppq() / takeFrom_.map.ppq(); };
    if (to.map.ppq() != takeFrom_.map.ppq()) {
        for (Note& n : pending_) {
            n.start = sameBeat(n.start);
            n.duration = std::max<Tick>(1, sameBeat(n.duration));
        }
        pendingStart_ = sameBeat(pendingStart_);
    }
    takeFrom_ = to;
    status_ = tr("The recording is now for the track \"%1\". Keep it to write it there.").arg(to.trackName);
    emit stateChanged();
    return true;
}

bool MidiRecorder::arm(StableId track, QString* error) {
    const Track* t = findTrack(doc_->comp(), track);
    if (!t) return fail("record.no_track", tr("There is no track to arm."), error);
    if (t->locked) return fail("edit.locked", tr("The track is locked: unlock it to record into it."), error);
    armed_ = track;
    armedSong_ = doc_->shownSong();
    input_->setReconnectSameName(true);  // MG-1434: the armed track finds the same input again after a replug
    status_ = tr("Armed for recording: %1").arg(armedTrackName());
    emit stateChanged();
    return true;
}

void MidiRecorder::disarm() {
    if (recording()) stop();
    armed_ = 0;
    input_->setReconnectSameName(false);
    status_ = tr("Record arm off");
    emit stateChanged();
}

bool MidiRecorder::start(QString* error) {
    if (!armed_) return fail("record.not_armed", tr("Arm a track first (Transport > Record arm active track)."), error);
    if (recording() || hasPendingTake()) return fail("record.busy", tr("Keep or discard the last recording first."), error);
    const Track* t = findTrack(doc_->comp(), armed_);
    if (!t) return fail("record.no_track", tr("The armed track no longer exists."), error);
    if (t->locked) return fail("edit.locked", tr("The armed track is locked: unlock it to record into it."), error);
    if (input_->state() != qt::MidiInputService::State::Connected)
        return fail("record.no_input", tr("Choose a MIDI input first (Transport > MIDI devices)."), error);
    takeFrom_ = placeOf(*t);
    const std::int64_t now = input_->clockMs();
    lastMs_ = now;
    takeStart_ = startTick_ ? std::max<Tick>(0, startTick_()) : 0;
    inputLost_ = false;
    // MG-1573: the count-in plays first (playback only); the take starts after it and drops notes begun during it.
    countInMs_ = 0;
    if (countIn_.bars > 0) {
        auto plan = midi::countin::countInPlan(doc_->comp(), takeStart_, countIn_);
        if (!plan.ok()) return fail(QString::fromStdString(plan.error().code), QString::fromStdString(plan.error().message), error);
        countInMs_ = plan.value().lengthMs;
        const bool played = clickPlay_ && clickPlay_(plan.value().click);
        origin_ = now + countInMs_;
        capture_.start(origin_, midi::recording::BeforeOrigin::Drop);
        status_ = tr("%1, then recording into %2").arg(QString::fromStdString(midi::countin::countInText(countIn_)), armedTrackName());
        if (!played) status_ += tr(" (the click could not be played: choose a MIDI output)");
        const std::int64_t origin = origin_;
        QTimer::singleShot(static_cast<int>(countInMs_), this, [this, origin] {
            if (!recording() || origin_ != origin) return;
            status_ = tr("Recording into %1").arg(takeFrom_.trackName);
            emit stateChanged();
        });
    } else {
        origin_ = now;
        capture_.start(origin_);
        status_ = tr("Recording into %1").arg(takeFrom_.trackName);
    }
    emit stateChanged();
    return true;
}

void MidiRecorder::onMessage(const midi::live::ShortMessage& m) {
    if (!capture_.active()) return;
    lastMs_ = std::max(lastMs_, m.timeMs);
    capture_.feed(m);
}

void MidiRecorder::onInputState() {
    if (armed_ && !capture_.active() && input_->state() == qt::MidiInputService::State::Connected && input_->reason() == "reconnected") {
        // MG-1434: the same-named input came back; the arm still points at the track (no take is started).
        status_ = tr("MIDI input %1 is back: %2 is armed on it again (%3)").arg(input_->deviceName(), armedTrackName(), input_->latencyText());
        emit stateChanged();
        return;
    }
    if (!capture_.active() || input_->state() == qt::MidiInputService::State::Connected) return;
    // Input lost (or turned off) while recording: stop and keep what was captured for review (FR-010).
    inputLost_ = true;
    stop();
    if (hasPendingTake()) {
        status_ = tr("Recording stopped, input lost: %1 notes are ready to review").arg(pending_.size());
        emit stateChanged();
    }
}

bool MidiRecorder::stop(QString* error) {
    if (!capture_.active()) return fail("record.not_recording", tr("Not recording."), error);
    const std::int64_t stopMs = std::max(lastMs_, input_->clockMs());
    if (stopMs < origin_) {  // MG-1573: stopped during the count-in: nothing is kept, the click stops
        capture_.cancel();
        if (clickStop_) clickStop_();
        pending_.clear();
        return fail("record.count_in_stopped", tr("Recording stopped during the count-in."), error);
    }
    const auto take = capture_.finish(stopMs);
    if (take.empty()) {
        pending_.clear();
        return fail("record.empty", tr("Nothing was recorded."), error);
    }
    pending_ = midi::recording::takeToNotes(take, takeFrom_.map, takeStart_);
    pendingStart_ = takeStart_;
    status_ = tr("Recording ready: %1 notes for %2").arg(pending_.size()).arg(takeFrom_.trackName);
    emit stateChanged();
    return true;
}

std::vector<Note> MidiRecorder::quantizedPreview(Tick grid, int strengthPercent) const {
    return midi::recording::quantizePreview(pending_, grid, strengthPercent);
}

bool MidiRecorder::keep(bool quantized, Tick grid, int strengthPercent, QString* error) {
    if (pending_.empty()) return fail("record.empty", tr("There is no recording to keep."), error);
    const std::vector<Note> notes = quantized ? quantizedPreview(grid, strengthPercent) : pending_;
    const StableId track = takeFrom_.track;
    if (!songOfTakeIsHere())
        return fail("record.other_song", tr("This recording was played for \"%1\", and another song is open now. The recording waits until that song is back, or until you arm a track here and press Use the armed track.").arg(takeFrom_.title), error);
    if (!takeTrackIsHere())
        return fail("record.no_track", tr("The track \"%1\" is no longer in the song. The recording waits: bring the track back with Undo or Redo, or arm another one and press Use the armed track.").arg(takeFrom_.trackName), error);
    QString err;
    // Exactly one document step: one undo entry, or one workspace version when attached (locks re-checked there).
    if (!doc_->apply(quantized ? tr("Record notes (quantized)") : tr("Record notes"),
                     [&](Composition& c) { return midi::recording::applyTake(c, track, notes); }, &err)) {
        if (err.contains("unlock") || err.contains("locked")) err = tr("The track is locked: the recording was not written. %1").arg(err);
        return fail("record.refused", err, error);
    }
    const std::size_t n = notes.size();
    pending_.clear();
    inputLost_ = false;
    status_ = tr("Kept the recording: %1 notes added").arg(n);
    emit stateChanged();
    return true;
}

void MidiRecorder::discard() {
    if (capture_.active()) capture_.cancel();
    pending_.clear();
    inputLost_ = false;
    status_ = tr("Recording discarded");
    emit stateChanged();
}

}  // namespace mg::gui
