#pragma once
// MG-3540 lane export: puts the parts of a song onto the lanes of a DAW layout (core/daw_layout.h). The result is a
// temporary song with one track per lane, which the production export (export/production_midi.h) writes as one file and as
// a folder of lane files. The song itself is never changed. Contract: specs/3540-mg-3540-lane-export/contracts/lane-export.md.
// MG-3541: a lane's note map, range and key switches apply to its track only; contract: note-maps.md of specs/3541-mg-3541-lane-note-maps.
// Pure C++20 (mg_core): no Qt, no network, no file access.
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/daw_layout.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/production_midi.h"

namespace mg::exporter {

struct LaneAssignment {
    std::string part;  // the part's name (any letter case), or its number in the song counted from 1
    int lane = 0;
    // MG-3591: one part chosen by index (0-based) when set, for a caller that resolved a stable id; `part` is then only
    // shown in messages and is never read as a name or a number.
    std::optional<std::size_t> index;
};
struct LaneOptions {
    bool keepEmpty = false;     // also a track for every lane without music
    bool keepSounds = false;    // keep program changes, bank selects and a volume and pan set once; at most 15 lanes that are no drum lanes
    bool excludeMuted = false;
    std::vector<LaneAssignment> assign;
};

// Where one part of the song went.
struct LanePart {
    std::size_t number = 0;  // in the song, counted from 1
    std::string name;
    bool muted = false;
    int notes = 0;
    std::string reason;  // assigned | words | drum group | sound | role | none (own track) | left out
    std::vector<std::pair<int, int>> lanes;  // lane number, notes
};

enum class LaneKind { Part, DrumSplit, Double, Empty };
std::string laneKindName(LaneKind k);  // part, drum split, double, empty

struct LaneTrack {
    int number = 0;
    std::string name;
    bool extra = false;                // a part that no lane takes; numbered after the layout's lanes
    LaneKind kind = LaneKind::Empty;
    int doubleOf = 0;                  // Double: the number of the lane with the same notes
    int track = -1;                    // index into LaneSong::song.tracks; -1 = not written
    int notes = 0;
    int doubled = 0;                   // notes that two parts of this lane play together, written once
    std::vector<std::size_t> parts;    // LanePart::number
    // MG-3541. Unset: the layout has no such setting for this lane.
    std::optional<int> mapped;                 // notes that the note map moved to another key
    std::optional<std::pair<int, int>> range;  // the lane's allowed keys
    int outOfRange = 0, lowest = -1, highest = -1;  // written notes outside the range; lowest and highest key
    std::optional<int> keySwitches;            // key switches written before the notes
    std::string color, description;
};

struct LaneSong {
    Composition song;               // one track per written lane, named "09 Picked bass"
    std::string layout;             // the layout's name
    std::vector<LaneTrack> lanes;   // every lane of the layout, then the extra tracks
    std::vector<LanePart> parts;
    std::vector<std::string> notes;  // everything that is not written or sounds different, one line each
    int notesIn = 0, notesOut = 0, doubled = 0;  // notesIn == notesOut + doubled
    bool keepSounds = false;
};

// "VOICE LINE=18,3=9" as LaneOptions::assign. An item ends at a comma after "=NUMBER", so a part's name may hold a comma or '='.
// Refusal: lanes.assign.
Result<std::vector<LaneAssignment>> parseLaneAssignments(const std::string& text);

// A lane has the same channel in every song: drum lanes (those with drum groups) the percussion channel, the others the
// remaining 15 in turn, whatever is on them. Only with keepSounds the written lanes take them in turn, each its own.
// Refusals: lanes.empty, lanes.assign, lanes.channels.
Result<LaneSong> buildLaneSong(const Composition& c, const LaneLayout& layout, const LaneOptions& opt = {});
// The options with which the production export writes a lane song.
ProductionOptions laneProductionOptions(const LaneSong& s);
Json laneReportJson(const LaneSong& s);                   // schema mg.lane_export version 1
// What needs attention: parts on a track of their own, notes out of range and the notes. `all` adds every part and lane.
std::vector<std::string> laneReportLines(const LaneSong& s, bool all);

// MG-3542: the songs of an album on one layout, in memory. Every file has every lane of the layout, also the empty ones, so
// that one DAW set fits them all.
struct LaneAlbumSong {
    std::string title;
    const Composition* song = nullptr;
};
struct LaneAlbumFile {
    std::string number;  // the song's number in the album: 01, or 001 in an album of more than 99 songs
    std::string name;    // "01 Title.mid"
    LaneSong lanes;
    std::vector<std::uint8_t> bytes;
    std::string sha256;
    midi::SmfExportReport midiReport;
};
inline constexpr std::size_t kMaxLaneAlbumSongs = 999;
Status checkLaneAlbumSize(std::size_t songs);  // lanes.album: no song, or too many
// opt.keepEmpty is always on here. opt.assign names parts, not part numbers, and holds for every song that has such a part;
// one that fits no song is refused. Refusals: lanes.album and those of buildLaneSong, with the song's number; then there is no
// file at all.
Result<std::vector<LaneAlbumFile>> buildLaneAlbum(const std::vector<LaneAlbumSong>& songs, const LaneLayout& layout, LaneOptions opt = {});
// One line for each part name that is not on the same lane in every song that has it:
// "Glow": lane 17 in song 01, own track in song 03. Drum parts divided by drum do not count.
std::vector<std::string> laneAlbumDifferences(const std::vector<LaneAlbumFile>& files);
Json laneAlbumReportJson(const LaneLayout& layout, const std::vector<LaneAlbumFile>& files);  // schema mg.lane_album version 1

}  // namespace mg::exporter
