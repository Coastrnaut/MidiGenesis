// MG-428 roll <-> transport bridge.
#include "pianoroll_transport.h"

#include "pianoroll_raster.h"

namespace mg::gui {

using namespace mg::roll;
using mg::transport::PlayState;
using mg::transport::TransportOwner;

namespace {
// The player reports positions quantized to audio frames, so a seek to a tick's time can come back up to one frame
// early and floor to the previous tick. Display tolerance: one frame at 44.1 kHz (22.7 us, far below one tick at any
// practical tempo). Display only; seeks still send the exact tick time.
constexpr double kFrameTolerance = 1.0 / 44100.0;
Tick displayTick(const TimeMap& map, double seconds) { return seconds > 0.0 ? tickAtSeconds(map, seconds + kFrameTolerance) : 0; }
}  // namespace

RollTransportBridge::RollTransportBridge(qt::TransportService* service, LayeredRollWidget* roll, const Composition* song,
                                         QObject* parent)
    : QObject(parent), service_(service), roll_(roll), song_(song) {
    timer_.setInterval(kRefreshMs);
    connect(&timer_, &QTimer::timeout, this, &RollTransportBridge::refresh);
    if (service_) connect(service_, &qt::TransportService::stateChanged, this, &RollTransportBridge::refresh);
    if (roll_) {
        connect(roll_, &LayeredRollWidget::seekRequested, this, &RollTransportBridge::onSeek);
        connect(roll_, &LayeredRollWidget::loopRequested, this, &RollTransportBridge::onLoop);
        connect(roll_, &LayeredRollWidget::loopClearRequested, this, &RollTransportBridge::onLoopClear);
    }
    refresh();
}

void RollTransportBridge::refresh() {
    if (!service_ || !roll_ || !song_) return;
    const transport::TransportSnapshot s = service_->snapshot();
    PlayheadView p = last_;
    if (s.owner == TransportOwner::Song) {
        p.stale = s.stale;
        p.visible = !s.stale;
        p.playing = s.state == PlayState::Playing;
        p.tick = displayTick(song_->timeMap, s.position);
        p.loop = s.loopEnd > s.loopStart
                     ? TickRange{displayTick(song_->timeMap, s.loopStart), displayTick(song_->timeMap, s.loopEnd)}
                     : TickRange{};
    } else {
        p.playing = false;  // another owner: keep the last song position, not moving
    }
    if (p.playing && !wasPlaying_) roll_->followController().onPlaybackStarted();
    wasPlaying_ = p.playing;
    if (p.playing && !timer_.isActive()) timer_.start();
    if (!p.playing && timer_.isActive()) timer_.stop();
    last_ = p;
    roll_->setPlayhead(p);
}

bool RollTransportBridge::songLoaded(QString* why) {
    if (!service_) {
        *why = tr("Nothing to play: no transport is connected.");
        return false;
    }
    const transport::TransportSnapshot s = service_->snapshot();
    if (s.owner != TransportOwner::Song) {
        *why = tr("Nothing to play: the song is not loaded in the transport.");
        return false;
    }
    if (s.stale) {
        *why = tr("Playback is out of date with the song: load it again before seeking.");
        return false;
    }
    return true;
}

void RollTransportBridge::onSeek(mg::Tick tick) {
    ++seeks_;
    QString why;
    if (!song_ || !songLoaded(&why)) {
        refusal_ = why;
        roll_->setPlaybackStatus(why);
        return;
    }
    refusal_.clear();
    service_->seek(secondsAtTick(song_->timeMap, tick));
    refresh();
}

void RollTransportBridge::onLoop(TickRange range) {
    ++loops_;
    QString why;
    if (!song_ || !songLoaded(&why)) {
        refusal_ = why;
        roll_->setPlaybackStatus(why);
        return;
    }
    refusal_.clear();
    service_->setLoop(secondsAtTick(song_->timeMap, range.begin), secondsAtTick(song_->timeMap, range.end));
    refresh();
}

void RollTransportBridge::onLoopClear() {
    ++loops_;
    if (service_) service_->setLoop(0.0, 0.0);
    refresh();
}

}  // namespace mg::gui
