#pragma once
// MG-438 track management: rename, reorder, add/remove, instrument, group and colour tracks. Qt-free, part of mg_core
// (module `arrange`). Contract: specs/438-mg-438-track-management/contracts/track-ops.md.
//
// Song operations mutate a Composition and leave it unchanged on any error; the studio applies each one through
// StudioDocument::apply as exactly one undo step (the MG-327 workspace bridge calls the same functions inside one
// revision transaction). Track identities never change; added tracks get Composition::allocateId() (nextId is
// persisted, so a removed identity is never reissued). Removal is two-step: prepareRemoval() issues a confirmation bound
// to the track and to the song fingerprint, and removeTrack() refuses anything else. Locked tracks refuse rename,
// instrument change and removal; order and group stay editable. Colours are view preferences owned by the MG-409
// track layer model and checked for contrast by MG-410; they are never written into the song.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/palette.h"

namespace mg::arrange {

inline constexpr std::size_t kMaxTrackNameBytes = 64;
inline constexpr std::size_t kMaxGroupBytes = 64;

// Trims spaces and tabs; errors track.bad_name (empty, > 64 bytes, a character below 0x20).
Result<std::string> normalizeTrackName(const std::string& name);

// Errors: track.unknown, track.locked, track.bad_name, track.no_change.
Status renameTrack(Composition& c, StableId id, std::string name);
// Moves the track to `index` in the song's track order (clamped to the end). Errors: track.unknown, track.no_change.
Status moveTrack(Composition& c, StableId id, std::size_t index);

struct NewTrack {
    std::string name;
    TrackRole role = TrackRole::Other;
    int program = 0;
};
struct AddedTrack {
    StableId id = 0;
    int channel = 0;
    std::string notice;  // non-empty when the channel is shared with another track
};
// Appends a track. Drums/Percussion use channel index 9; others the lowest unused index in 0..15 except 9, else the
// lowest least-used one (notice). Errors: track.bad_name, track.bad_program.
Result<AddedTrack> addTrack(Composition& c, const NewTrack& t);
// Channel addTrack would choose (exposed for the panel and tests).
int chooseChannel(const Composition& c, TrackRole role, std::string* notice = nullptr);

struct RemovalConfirmation {
    StableId track = 0;
    std::string fingerprint;  // tl::songFingerprint of the song it was issued for
    std::string name;
    std::size_t notes = 0;
    std::size_t controls = 0;
    std::string text() const;  // "Remove track 'X' (track N)? Its 12 notes and 3 controller events will be removed. ..."
};
// Errors: track.unknown, track.locked.
Result<RemovalConfirmation> prepareRemoval(const Composition& c, StableId id);
// Errors: track.confirmation_required (no or empty confirmation), track.stale_confirmation (song changed),
// track.unknown, track.locked.
Status removeTrack(Composition& c, const RemovalConfirmation& confirmation);

// Errors: track.unknown, track.locked, track.bad_program, track.no_change.
Status setTrackInstrument(Composition& c, StableId id, int program);
// MG-3552: the track keeps its sound for listening here, and MIDI files name no instrument for it, so that the one in the DAW is
// used. setTrackInstrument takes this back. Errors: track.unknown, track.locked, track.no_change.
Status leaveInstrumentOut(Composition& c, StableId id);
// Sets (or clears with "") the group label of every listed track. Errors: track.unknown, track.bad_group,
// track.no_change (every listed track already has that group).
Status setTrackGroup(Composition& c, const std::vector<StableId>& ids, std::string group);
std::vector<std::string> trackGroups(const Composition& c);  // sorted, unique, non-empty

// View preference: validates "#RRGGBB" and contrast in theme `t`, then stores it in the layer model (nullopt = palette
// colour). Errors: pianoroll.color_malformed, pianoroll.color_low_contrast, pianoroll.unknown_track.
Status setTrackColor(roll::TrackLayerModel& layers, const roll::TrackPalette& p, roll::Theme t, StableId id,
                     std::optional<std::string> color);

}  // namespace mg::arrange
