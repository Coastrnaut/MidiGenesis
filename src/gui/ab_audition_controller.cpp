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

std::vector<const Composition*> AbAuditionController::sides() const {
    if (!pair_) return {};
    return {&pair_->a, &pair_->b};
}

double AbAuditionController::origin() const {
    if (!plan_) return 0.0;
    return plan_->originSeconds[static_cast<std::size_t>(indexOf(active_))];
}

void AbAuditionController::setSideLabels(const QString& a, const QString& b) {
    labelA_ = a;
    labelB_ = b;
    emit stateChanged();
}

void AbAuditionController::setAlignment(exporter::AbAlignment alignment) {
    if (alignment == alignment_) return;
    alignment_ = alignment;
    emit stateChanged();
}

QString AbAuditionController::stateWord() const {
    if (!pair_) return cleared_ ? tr("cleared") : tr("not loaded");
    if (playing()) return tr("playing");
    return stopped_ ? tr("stopped") : tr("paused");
}

Status AbAuditionController::load(const Composition& original, const Composition& candidate, const exporter::PreviewMix& mix, const QString& idA,
                                  const QString& idB, const exporter::SynthBackend* backend) {
    if (beforeLoad_) beforeLoad_();
    halt();
    pair_ = exporter::prepareAbPair(original, candidate, mix, idA.toStdString(), idB.toStdString());
    backend_ = backend;
    active_ = AbSide::A;
    stale_ = false;
    cleared_ = false;
    stopped_ = true;
    lastReleaseCount_ = 0;
    lastAllNotesOff_.clear();
    outputError_.clear();
    loop_.reset();
    lastSwitch_.clear();
    // MG-1073: keep the start bar when it fits the new pair, else bar 1; a pair without notes has no aligned plan.
    plan_.reset();
    if (auto p = exporter::planAlignedAudition(sides(), startBar_); p.ok()) {
        plan_ = p.value();
    } else if (startBar_ != 1) {
        startBar_ = 1;
        if (auto p1 = exporter::planAlignedAudition(sides(), 1); p1.ok()) plan_ = p1.value();
    }
    Status st = output_ == Output::InApp ? loadSide(AbSide::A) : okStatus();
    if (st.ok() && output_ == Output::InApp && origin() > 0.0) transport_->seek(origin());
    externalFrom_ = origin();
    emit stateChanged();
    return st;
}

Status AbAuditionController::setOutput(Output o) {
    if (o == Output::ExternalMidi && (!midi_ || midi_->state() != qt::MidiOutputService::State::Connected))
        return Status::fail("midi.no_output", "choose a connected MIDI output first");
    if (o == output_) return okStatus();
    const double pos = position();
    const bool wasPlaying = playing();
    halt();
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
    if (!pair_) return Status::fail("ab.not_loaded", "nothing loaded; load an original and a candidate first");
    if (stale_) return Status::fail("ab.stale", "the song or the candidate changed; load the comparison again");
    const bool fromOrigin = stopped_;  // MG-1073: a stopped audition starts at the start bar's first beat
    stopped_ = false;
    if (output_ == Output::ExternalMidi) {
        if (fromOrigin) externalFrom_ = origin();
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
    if (fromOrigin) transport_->seek(origin());
    auto st = transport_->play();
    emit stateChanged();
    return st;
}

void AbAuditionController::pause() {
    if (playing()) stopped_ = false;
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

void AbAuditionController::halt() {
    if (externalPlaying_ && midi_) midi_->stop();
    externalPlaying_ = false;
    externalFrom_ = 0.0;
    if (transport_->isOwner(TransportOwner::CandidateAudition)) transport_->stop();
}

void AbAuditionController::stop() {
    // The release list of the aligned plan (what was sounding) is taken before anything stops.
    lastReleaseCount_ = 0;
    lastAllNotesOff_.clear();
    if (pair_ && plan_) {
        if (auto s = exporter::planAlignedStop(*plan_, sides(), indexOf(active_), position()); s.ok()) {
            lastReleaseCount_ = static_cast<int>(s.value().release.size());
            lastAllNotesOff_ = s.value().allNotesOff;
        }
    }
    // External output: the safe reset (note-offs, then all-notes-off on every channel), also when idle (panic).
    const bool external = externalPlaying_ || output_ == Output::ExternalMidi;
    externalPlaying_ = false;  // the safe reset below is the only one sent
    halt();
    outputError_.clear();
    if (external && midi_) {
        midi_->stop();
        if (midi_->state() != qt::MidiOutputService::State::Connected) outputError_ = midi_->statusText();
    }
    // Back to the start bar of the active side.
    if (pair_ && !stale_) {
        externalFrom_ = origin();
        if (output_ == Output::InApp && transport_->isOwner(TransportOwner::CandidateAudition)) transport_->seek(origin());
    }
    stopped_ = true;
    emit stateChanged();
}

void AbAuditionController::cancel() {
    stop();
    if (transport_->isOwner(TransportOwner::CandidateAudition)) transport_->release(TransportOwner::CandidateAudition);
    const bool had = pair_.has_value();
    pair_.reset();
    plan_.reset();
    loop_.reset();
    stale_ = false;
    lastSwitch_.clear();
    externalFrom_ = 0.0;
    active_ = AbSide::A;
    cleared_ = had || cleared_;
    emit stateChanged();
}

Status AbAuditionController::setStartBar(int bar) {
    if (!pair_) return Status::fail("ab.not_loaded", "nothing loaded; load an original and a candidate first");
    if (stale_) return Status::fail("ab.stale", "the song or the candidate changed; load the comparison again");
    auto p = exporter::planAlignedAudition(sides(), bar);
    if (!p.ok()) return p.error();
    halt();
    startBar_ = bar;
    plan_ = p.value();
    stopped_ = true;
    externalFrom_ = origin();
    if (output_ == Output::InApp) {
        if (!transport_->isOwner(TransportOwner::CandidateAudition) || transport_->snapshot().label != exporter::abSideName(active_)) {
            if (auto st = loadSide(active_); !st.ok()) {
                emit stateChanged();
                return st;
            }
        }
        transport_->seek(origin());
    }
    emit stateChanged();
    return okStatus();
}

Status AbAuditionController::switchTo(AbSide side) {
    if (!pair_) return Status::fail("ab.not_loaded", "nothing loaded; load an original and a candidate first");
    if (stale_) return Status::fail("ab.stale", "the song or the candidate changed; load the comparison again");
    if (side == active_) return okStatus();
    const Composition& from = activeSong();
    const Composition& to = side == AbSide::A ? pair_->a : pair_->b;
    const bool wasPlaying = playing();
    const double pos = position();
    auto plan = exporter::planAbSwitch(from, to, pos, wasPlaying, side);
    // MG-1073: the aligned plan names the notes released by the switch and never lands before the target's origin.
    lastReleaseCount_ = 0;
    lastAllNotesOff_.clear();
    if (plan_) {
        if (auto al = exporter::planAlignedSwitch(*plan_, sides(), indexOf(active_), indexOf(side), pos, wasPlaying); al.ok()) {
            lastReleaseCount_ = static_cast<int>(al.value().release.size());
            if (al.value().toSeconds != plan.toSeconds) {
                plan.toSeconds = al.value().toSeconds;
                plan.text = exporter::planAbSwitch(to, to, plan.toSeconds, wasPlaying, side).text;
            }
        }
    }
    // Keep the loop window on the same ticks (MG-501).
    double loopA = 0.0, loopB = 0.0;
    if (output_ == Output::InApp)
        if (const auto snap = transport_->snapshot(); snap.loopEnd > snap.loopStart) {
            loopA = to.timeMap.tickToSeconds(from.timeMap.secondsToTick(snap.loopStart));
            loopB = to.timeMap.tickToSeconds(from.timeMap.secondsToTick(snap.loopEnd));
        }
    if (alignment_ == exporter::AbAlignment::ElapsedTime) {
        const double targetOrigin = plan_ ? plan_->originSeconds[static_cast<std::size_t>(indexOf(side))] : 0.0;
        plan = exporter::planElapsedSwitch(to, pos, wasPlaying, side, targetOrigin, loopA, loopB);
        stopped_ = false;  // the next Play starts where this switch landed, not at the start bar
    }
    if (output_ == Output::ExternalMidi) {
        if (externalPlaying_ && midi_) midi_->stop();  // the boundary: safe reset before the other side
        externalPlaying_ = false;
        active_ = side;
        externalFrom_ = plan.toSeconds;
    } else {
        transport_->stop();  // the boundary: nothing of the old side keeps playing
        active_ = side;
        if (auto st = loadSide(side); !st.ok()) return st;
        if (loopB > loopA) transport_->setLoop(loopA, loopB);
        transport_->seek(plan.toSeconds);
    }
    ++switches_;
    lastSwitch_ = QString::fromStdString(plan.text);
    emit stateChanged();
    return plan.resume ? play() : okStatus();
}

Status AbAuditionController::setLoopRegion(int fromBar, int toBar, int leadInBars, int leadOutBars) {
    if (!pair_) return Status::fail("ab.not_loaded", "nothing loaded; load an original and a candidate first");
    if (stale_) return Status::fail("ab.stale", "the song or the candidate changed; load the comparison again");
    if (output_ == Output::ExternalMidi) return Status::fail("ab.loop_external", "looping is available for in-app playback only");
    auto plan = transport::planLoopRegion(activeSong(), fromBar, toBar, leadInBars, leadOutBars);
    if (!plan.ok()) return plan.error();
    if (!transport_->isOwner(TransportOwner::CandidateAudition) || transport_->snapshot().label != exporter::abSideName(active_)) {
        if (auto st = loadSide(active_); !st.ok()) return st;
    }
    loop_ = plan.value();
    stopped_ = false;  // the loop sets its own position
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
    halt();
    stale_ = true;
    transport_->invalidate(TransportOwner::CandidateAudition);
    emit stateChanged();
}

QString AbAuditionController::describe() const {
    if (!pair_) return cleared_ ? tr("A/B: preview cleared; nothing loaded.") : tr("A/B: nothing loaded.");
    if (stale_) return tr("A/B: out of date with the song or the candidate; load the comparison again.");
    const auto pos = activeSong().timeMap.positionAtSeconds(position());
    return tr("A/B: %1 %2 at bar %3 beat %4%5; A = %6, B = %7 (same instruments, volumes and mix).")
        .arg(QString::fromLatin1(exporter::abSideName(active_)), playing() ? tr("playing") : tr("paused"))
        .arg(pos.bar + 1)
        .arg(pos.beat + 1)
        .arg(output_ == Output::ExternalMidi ? tr(" on the external MIDI output") : QString(), labelA_, labelB_) +
           (loop_ ? QStringLiteral(" ") + QString::fromStdString(loop_->text()) + QLatin1Char('.') : QString());
}

}  // namespace mg::gui
