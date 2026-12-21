// MG-512 Qt-free transport state machine.
#include "midigenesis/core/transport.h"

#include <algorithm>
#include <cmath>

namespace mg::transport {

const char* ownerName(TransportOwner o) {
    switch (o) {
        case TransportOwner::None: return "none";
        case TransportOwner::Song: return "song";
        case TransportOwner::InstrumentPreview: return "instrument_preview";
        case TransportOwner::CandidateAudition: return "candidate_audition";
    }
    return "none";
}

const char* playStateName(PlayState s) {
    switch (s) {
        case PlayState::Stopped: return "stopped";
        case PlayState::Playing: return "playing";
        case PlayState::Paused: return "paused";
    }
    return "stopped";
}

const char* eventKindName(TransportEvent::Kind k) {
    using K = TransportEvent::Kind;
    switch (k) {
        case K::Claimed: return "claimed";
        case K::Preempted: return "preempted";
        case K::Played: return "played";
        case K::Paused: return "paused";
        case K::Stopped: return "stopped";
        case K::Sought: return "sought";
        case K::Invalidated: return "invalidated";
        case K::Released: return "released";
        case K::Ended: return "ended";
    }
    return "claimed";
}

void TransportState::log(TransportEvent::Kind k, TransportOwner o) {
    events_.push_back({k, o, s_.position, s_.owner != TransportOwner::None && s_.position > s_.contentEnd});  // MG-2549
    if (events_.size() > 4096) events_.erase(events_.begin(), events_.begin() + 1024);  // bounded session log
}

Status TransportState::claim(TransportOwner owner, std::string label, std::string contentKey, double durationSeconds, double contentEndSeconds) {
    if (owner == TransportOwner::None) return Status::fail("transport.bad_owner", "a transport claim needs an owner");
    if (!(durationSeconds > 0.0) || !std::isfinite(durationSeconds))
        return Status::fail("transport.empty", "nothing to play: the material is empty");
    const TransportOwner previous = s_.owner;
    if (previous != TransportOwner::None && s_.state != PlayState::Stopped) {
        s_.state = PlayState::Stopped;
        log(TransportEvent::Kind::Stopped, previous);
    }
    if (previous != TransportOwner::None && previous != owner) log(TransportEvent::Kind::Preempted, previous);
    s_ = TransportSnapshot{};
    s_.owner = owner;
    s_.label = std::move(label);
    s_.contentKey = std::move(contentKey);
    s_.duration = durationSeconds;
    s_.contentEnd = std::isfinite(contentEndSeconds) && contentEndSeconds >= 0.0 ? std::min(contentEndSeconds, durationSeconds) : durationSeconds;
    log(TransportEvent::Kind::Claimed, owner);
    return okStatus();
}

bool TransportState::isCurrent(TransportOwner owner, std::string_view contentKey) const {
    return owner != TransportOwner::None && s_.owner == owner && s_.contentKey == contentKey && !s_.stale;
}

Status TransportState::play() {
    if (s_.owner == TransportOwner::None) return Status::fail("transport.nothing_loaded", "nothing is loaded in the transport");
    if (s_.stale) return Status::fail("transport.stale", "the loaded material is out of date; reload it before playing");
    if (s_.position >= s_.duration) s_.position = 0.0;
    s_.state = PlayState::Playing;
    log(TransportEvent::Kind::Played, s_.owner);
    return okStatus();
}

void TransportState::pause() {
    if (s_.state != PlayState::Playing) return;
    s_.state = PlayState::Paused;
    log(TransportEvent::Kind::Paused, s_.owner);
}

void TransportState::stop() {
    if (s_.owner == TransportOwner::None) return;
    s_.state = PlayState::Stopped;
    s_.position = 0.0;
    log(TransportEvent::Kind::Stopped, s_.owner);
}

void TransportState::seek(double seconds) {
    if (s_.owner == TransportOwner::None) return;
    if (!std::isfinite(seconds)) seconds = 0.0;
    s_.position = std::clamp(seconds, 0.0, s_.duration);
    if (s_.position >= s_.duration && s_.state == PlayState::Playing) s_.state = PlayState::Paused;
    log(TransportEvent::Kind::Sought, s_.owner);
}

void TransportState::setLoop(double a, double b) {
    if (s_.owner == TransportOwner::None) return;
    a = std::clamp(std::isfinite(a) ? a : 0.0, 0.0, s_.duration);
    b = std::clamp(std::isfinite(b) ? b : 0.0, 0.0, s_.duration);
    if (b <= a) a = b = 0.0;
    s_.loopStart = a;
    s_.loopEnd = b;
}

void TransportState::sync(double playerPosition, bool playerPlaying) {
    if (s_.owner == TransportOwner::None) return;
    s_.position = std::clamp(std::isfinite(playerPosition) ? playerPosition : 0.0, 0.0, s_.duration);
    if (s_.state == PlayState::Playing && !playerPlaying) {
        s_.state = PlayState::Paused;
        s_.position = s_.duration;
        log(TransportEvent::Kind::Ended, s_.owner);
    }
}

void TransportState::invalidate(TransportOwner owner) {
    if (owner == TransportOwner::None || s_.owner != owner) return;
    invalidateAll();
}

void TransportState::invalidateAll() {
    if (s_.owner == TransportOwner::None) return;
    s_.state = PlayState::Stopped;
    s_.position = 0.0;
    s_.stale = true;
    log(TransportEvent::Kind::Invalidated, s_.owner);
}

void TransportState::release(TransportOwner owner) {
    if (owner == TransportOwner::None || s_.owner != owner) return;
    s_.state = PlayState::Stopped;
    log(TransportEvent::Kind::Released, owner);
    s_ = TransportSnapshot{};
}

}  // namespace mg::transport
