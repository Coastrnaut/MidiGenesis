#pragma once
// MG-512 transport state (Qt-free): the single playback owner shared by the song transport, the instrument preview
// and candidate auditions. A claim preempts the previous owner (one notice each); play, pause, stop, seek and loop
// have the same meaning for every owner. The Qt TransportService (mg_qtsupport) mirrors these rules onto the one
// preview player. Session view state only: nothing here is persisted or touches the score.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::transport {

enum class TransportOwner { None, Song, InstrumentPreview, CandidateAudition };
enum class PlayState { Stopped, Playing, Paused };
const char* ownerName(TransportOwner o);    // none, song, instrument_preview, candidate_audition
const char* playStateName(PlayState s);     // stopped, playing, paused

struct TransportSnapshot {
    TransportOwner owner = TransportOwner::None;
    std::string label;       // e.g. a candidate id or "song"
    std::string contentKey;  // identifies the loaded material for the owner (same key + fresh = no reload)
    double duration = 0.0;   // seconds
    double position = 0.0;   // seconds, always within [0, duration]
    PlayState state = PlayState::Stopped;
    double loopStart = 0.0, loopEnd = 0.0;  // active only when loopEnd > loopStart
    bool stale = false;      // the loaded material no longer matches its source; play is refused
    // MG-2549: end of the last audible note (seconds); after it only the render's release tail sounds. Equals duration
    // when the claimer gives none.
    double contentEnd = 0.0;
};

struct TransportEvent {
    enum class Kind { Claimed, Preempted, Played, Paused, Stopped, Sought, Invalidated, Released, Ended };
    Kind kind = Kind::Claimed;
    TransportOwner owner = TransportOwner::None;
    double position = 0.0;
    bool releaseTail = false;  // MG-2549: position strictly after the owner's content end (in the release tail)
};
const char* eventKindName(TransportEvent::Kind k);

class TransportState {
public:
    // Errors: transport.bad_owner (None), transport.empty (duration <= 0 or not finite). A refused claim changes nothing.
    // MG-2549: contentEndSeconds is where the material's notes end (negative or not finite = duration; clamped to
    // [0, duration]). The previous owner's "stopped"/"preempted" entries carry its position at the call (the cut point;
    // the caller syncs it from the player first) and its release-tail mark.
    Status claim(TransportOwner owner, std::string label, std::string contentKey, double durationSeconds, double contentEndSeconds = -1.0);
    bool isCurrent(TransportOwner owner, std::string_view contentKey) const;
    // Errors: transport.nothing_loaded, transport.stale. Playing from the end restarts at 0.
    Status play();
    void pause();                       // Playing -> Paused (position kept); otherwise no-op
    void stop();                        // -> Stopped at 0 (no-op without an owner)
    void seek(double seconds);          // clamped to [0, duration]; reaching the end while playing pauses there
    void setLoop(double startSeconds, double endSeconds);  // end <= start clears; clamped to [0, duration]
    // Copies the player's real position; a player that stopped by itself while Playing means the end was reached.
    void sync(double playerPosition, bool playerPlaying);
    void invalidate(TransportOwner owner);  // only when it is the current owner: stop + stale
    void invalidateAll();                   // any owner: stop + stale (instrument backend changed)
    void release(TransportOwner owner);     // only the current owner can release
    const TransportSnapshot& snapshot() const { return s_; }
    const std::vector<TransportEvent>& events() const { return events_; }

private:
    void log(TransportEvent::Kind k, TransportOwner o);
    TransportSnapshot s_;
    std::vector<TransportEvent> events_;
};

}  // namespace mg::transport
