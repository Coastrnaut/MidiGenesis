#pragma once
// MG-4576: the playable range of each chart lane, and the check of a built song against it and against the key map of a
// render kit, before anything is rendered. The ranges are the factory judge's own list (factory_judge.h reads it here), so
// the check and the judge cannot differ. Findings are warnings for `chart lint` and `midi-export` only: they are never put
// among the chart's problems, stored with a song or counted by --strict-warnings, and no note is changed.
// Not to be confused with `studio chart check --lanes` (the caller's own list, an error) and with the sound check of
// finished music (must_sound.h keyState, which calls a key silent when the map says nothing about tested keys).
// Qt-free, no I/O. Spec: specs/4576-mg-4576-instrument-range-check-before-render/.
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_places.h"

namespace mg::analysis::ranges {

// Lowest and highest note per lane code, both playable. Funk: 20 lanes (FX is 0 to 127). Industrial: none known.
const std::map<std::string, std::pair<int, int>>& laneRanges(chart::Dialect d);

// The kit to check against: its key map and, when the person gave the kit's file, that file's SHA-256.
struct KitInput {
    std::optional<sound::Keymap> keymap;
    std::string name;  // the map's file name, for the messages
    std::optional<std::string> kitSha256;
};

// What a map says about a written key. Unlike sound::keyState a key is silent only when the map says it was tested.
enum class KitKey { Sounds, Silent, Untested };
KitKey kitKey(const sound::LaneSpec& lane, int written);

struct RangeFinding {
    std::string code;  // chart.range.instrument | chart.range.kit_silent | chart.range.kit_untested
    std::string lane;
    std::string side;                // low | high (instrument only)
    std::vector<int> pitches;        // the different notes, low to high
    int limit = 0;                   // instrument only: the nearest note the lane can play
    chart::ChartPlace place;         // of the first note
    int count = 0;                   // all sounding notes concerned
    std::vector<int> songBars;       // different, rising
    std::string keymapLane;          // kit only: the map's name of the lane
};
struct RangeReport {
    std::vector<RangeFinding> findings;  // by lane in track order: too low, too high, silent, not tested
    std::vector<std::string> noRange;    // lanes with notes and no known instrument range (never drum lanes)
    std::vector<std::string> notInMap;   // lanes with notes and no sure entry in the map that was used
    std::optional<std::string> keymapName, keymapSha256;  // given with the map
    std::string kit;                     // "" without a map, else same | other | not_compared
    bool otherDialect = false;           // the map's lane names are those of the other dialect
    bool keymapUsed = false;
    chart::Dialect dialect = chart::Dialect::Funk;
};
// Reads the sounding notes: after mutes, over, TAKE and transposition, without the notes the writer leaves out.
RangeReport checkRanges(const chart::BuiltSong& song, const chart::ChartDocument& doc, const KitInput& kit = {});

// One line per finding ("warning CODE: PLACE: TEXT"), then the lines on what was not checked ("note: ...").
std::vector<std::string> rangeLines(const RangeReport& r);
// {"warnings": [...], "not_checked": {"range", "kit"}} and, with a map, "keymap": {"file", "sha256", "kit", "used"}.
Json rangeJson(const RangeReport& r);

}  // namespace mg::analysis::ranges
