// MG-500 A/B playback through the single transport.
#include "ab_audition_controller.h"

#include <QElapsedTimer>
#include <algorithm>

#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/qt/transport.h"

namespace mg::gui {

using exporter::AbSide;
using transport::TransportOwner;

namespace {
QElapsedTimer& monotonic() {
    static QElapsedTimer t = [] {
        QElapsedTimer e;
        e.start();
        return e;
    }();
    return t;
}
}  // namespace

AbAuditionController::AbAuditionController(qt::TransportService* transport, qt::MidiOutputService* midi, QObject* parent)
    : QObject(parent), transport_(transport), midi_(midi) {}

std::int64_t AbAuditionController::now() const { return clock_ ? clock_() : monotonic().elapsed(); }

const Composition& AbAuditionController::activeSong() const {
    static const Composition empty;
    if (!pair_) return empty;
    return active_ == AbSide::A ? pair_->a : pair_->b;
}

Status AbAuditionController::loadSide(AbSide side) {
    const Composition& c = side == AbSide::A ? pair_->a : pair_->b;
    const std::string& key = side == AbSide::A ? pair_->keyA : pair_->keyB;
    return transport_->claimAndLoad(TransportOwner::CandidateAudition, QString::fromLatin1(exporter::abSideName(side)), QString::fromStdString(key), c,
                                    {}, backend_);
}

Status AbAuditionController::load(const Composition& original, const Composition& candidate, const exporter::PreviewMix& mix, const QString& idA,
                                  const QString& idB, const exporter::SynthBackend* backend) {
    stop();
    pair_ = exporter::prepareAbPair(original, candidate, mix, idA.toStdString(), idB.toStdString());
    backend_ = backend;
    active_ = AbSide::A;
    stale_ = false;
    loop_.reset();
    lastSwitch_.clear();
    Status st = output_ == Output::InApp ? loadSide(AbSide::A) : okStatus();
    emit stateChanged();
    return st;
}

Status AbAuditionController::setOutput(Output o) {
    if (o == Output::ExternalMidi && (!midi_ || midi_->state() != qt::MidiOutputService::State::Connected))
        return Status::fail("midi.no_output", "choose a connected MIDI output first");
    if (o == output_) return okStatus();
    const double pos = position();
    const bool wasPlaying = playing();
    stop();
    output_ = o;
    if (pair_ && !stale_ && output_ == Output::InApp) {
        if (auto st = loadSide(active_); !st.ok()) return st;
        transport_->seek(pos);
    } else {
        externalFrom_ = pos;
    }
    emit stateChanged();
    return wasPlaying ? play() : okStatus();
}

bool AbAuditionController::playing() const {
    if (output_ == Output::ExternalMidi) return externalPlaying_ && midi_ && midi_->playing();
    return transport_->isOwner(TransportOwner::CandidateAudition) && transport_->isPlaying();
}

double AbAuditionController::position() const {
    if (!pair_) return 0.0;
    if (output_ == Output::ExternalMidi) return externalPlaying_ ? externalFrom_ + double(now() - externalStartMs_) / 1000.0 : externalFrom_;
    if (!transport_->isOwner(TransportOwner::CandidateAudition)) return 0.0;
    return transport_->snapshot().position;
}

Status AbAuditionController::play() {
    if (!pair_) return Status::fail("ab.not_loaded", "load an original and a candidate first");
    if (stale_) return Status::fail("ab.stale", "the song or the candidate changed; load the comparison again");
    if (output_ == Output::ExternalMidi) {
        if (transport_->isPlaying()) transport_->stop();  // one sound source
        if (auto st = midi_->play(activeSong(), externalFrom_); !st.ok()) return st;
        externalStartMs_ = now();
        externalPlaying_ = true;
        emit stateChanged();
        return okStatus();
    }
    if (midi_ && midi_->playing()) midi_->stop();  // one sound source
    if (!transport_->isOwner(TransportOwner::CandidateAudition) || transport_->snapshot().label != exporter::abSideName(active_)) {
        if (auto st = loadSide(active_); !st.ok()) return st;
    }
    auto st = transport_->play();
    emit stateChanged();
    return st;
}

void AbAuditionController::pause() {
    if (output_ == Output::ExternalMidi) {
        if (externalPlaying_) {
            externalFrom_ = position();
            externalPlaying_ = false;
            if (midi_) midi_->stop();
        }
    } else if (transport_->isOwner(TransportOwner::CandidateAudition)) {
        transport_->pause();
    }
    emit stateChanged();
}

void AbAuditionController::stop() {
    if (externalPlaying_ && midi_) midi_->stop();
    externalPlaying_ = false;
    externalFrom_ = 0.0;
    if (transport_->isOwner(TransportOwner::CandidateAudition)) transport_->stop();
    emit stateChanged();
}

Status AbAuditionController::switchTo(AbSide side) {
    if (!pair_) return Status::fail("ab.not_loaded", "load an original and a candidate first");
    if (stale_) return Status::fail("ab.stale", "the song or the candidate changed; load the comparison again");
    if (side == active_) return okStatus();
    const Composition& from = activeSong();
    const Composition& to = side == AbSide::A ? pair_->a : pair_->b;
    const bool wasPlaying = playing();
    const auto plan = exporter::planAbSwitch(from, to, position(), wasPlaying, side);
    if (output_ == Output::ExternalMidi) {
        if (externalPlaying_ && midi_) midi_->stop();  // the boundary: safe reset before the other side
        externalPlaying_ = false;
        active_ = side;
        externalFrom_ = plan.toSeconds;
    } else {
        // Keep the loop window on the same ticks (MG-501).
        const auto snap = transport_->snapshot();
        const bool looping = snap.loopEnd > snap.loopStart;
        double loopA = 0.0, loopB = 0.0;
        if (looping) {
            loopA = to.timeMap.tickToSeconds(from.timeMap.secondsToTick(snap.loopStart));
            loopB = to.timeMap.tickToSeconds(from.timeMap.secondsToTick(snap.loopEnd));
        }
        transport_->stop();  // the boundary: nothing of the old side keeps playing
        active_ = side;
        if (auto st = loadSide(side); !st.ok()) return st;
        if (looping) transport_->setLoop(loopA, loopB);
        transport_->seek(plan.toSeconds);
    }
    ++switches_;
    lastSwitch_ = QString::fromStdString(plan.text);
    emit stateChanged();
    return plan.resume ? play() : okStatus();
}

Status AbAuditionController::setLoopRegion(int fromBar, int toBar, int leadInBars, int leadOutBars) {
    if (!pair_) return Status::fail("ab.not_loaded", "load an original and a candidate first");
    if (stale_) return Status::fail("ab.stale", "the song or the candidate changed; load the comparison again");
    if (output_ == Output::ExternalMidi) return Status::fail("ab.loop_external", "looping is available for in-app playback only");
    auto plan = transport::planLoopRegion(activeSong(), fromBar, toBar, leadInBars, leadOutBars);
    if (!plan.ok()) return plan.error();
    if (!transport_->isOwner(TransportOwner::CandidateAudition) || transport_->snapshot().label != exporter::abSideName(active_)) {
        if (auto st = loadSide(active_); !st.ok()) return st;
    }
    loop_ = plan.value();
    transport_->setLoop(loop_->contextStartSeconds, loop_->contextEndSeconds);
    transport_->seek(loop_->contextStartSeconds);
    emit stateChanged();
    return okStatus();
}

void AbAuditionController::clearLoop() {
    loop_.reset();
    if (transport_->isOwner(TransportOwner::CandidateAudition)) transport_->setLoop(0.0, 0.0);
    emit stateChanged();
}

void AbAuditionController::invalidate() {
    if (!pair_) return;
    stop();
    stale_ = true;
    transport_->invalidate(TransportOwner::CandidateAudition);
    emit stateChanged();
}

QString AbAuditionController::describe() const {
    if (!pair_) return tr("A/B: nothing loaded.");
    if (stale_) return tr("A/B: out of date with the song or the candidate; load the comparison again.");
    const auto pos = activeSong().timeMap.positionAtSeconds(position());
    return tr("A/B: %1 %2 at bar %3 beat %4%5; A = original, B = candidate (same instruments, volumes and mix).")
        .arg(QString::fromLatin1(exporter::abSideName(active_)), playing() ? tr("playing") : tr("paused"))
        .arg(pos.bar + 1)
        .arg(pos.beat + 1)
        .arg(output_ == Output::ExternalMidi ? tr(" on the external MIDI output") : QString()) +
           (loop_ ? QStringLiteral(" ") + QString::fromStdString(loop_->text()) + QLatin1Char('.') : QString());
}

}  // namespace mg::gui
