#pragma once
// MG-3539 DAW lane layout: a reusable, named list of the lanes (tracks) of one DAW set. A song is exported onto the lanes
// with export/lane_export.h. Contract: specs/3539-mg-3539-daw-lane-layout/contracts/layout-commands.md. The file format is
// JSON, schema "mg.daw_layout" version 1, with one written form. Pure C++20 (mg_core): no Qt, no network, no file access. It
// lives in core because an album stores it as well as the export; the names stay in mg::exporter.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::exporter {

inline constexpr const char* kLayoutSchema = "mg.daw_layout";
inline constexpr int kLayoutVersion = 1;
inline constexpr std::size_t kMaxLayoutLanes = 64;
inline constexpr int kMaxLaneNumber = 99;
inline constexpr std::size_t kMaxLaneWords = 24;
inline constexpr std::size_t kMaxLaneNameBytes = 48;
inline constexpr std::size_t kMaxLaneDescriptionBytes = 120;
inline constexpr std::size_t kMaxLayoutBytes = 1u << 20;

// A key the instrument understands as "from now on play like this". Chosen by the note's articulation, or by a word in the
// name of the part the note comes from (exactly one of the two is set).
struct LaneKeySwitch {
    int key = 0;
    std::string name;  // what the instrument calls it, 1..48 bytes
    std::optional<Articulation> articulation;
    std::string word;
    bool operator==(const LaneKeySwitch&) const = default;
};

// One key of the song and the key the instrument has it on. With a word the entry counts only for parts whose name holds
// it, before the entries without one: muted notes may have their own keys.
struct LaneKeyMap {
    int from = 0, to = 0;
    std::string word = {};
    bool operator==(const LaneKeyMap&) const = default;
};

struct Lane {
    int number = 0;                            // 1..99, unique
    std::string name;                          // 1..48 bytes, unique
    std::string description;                   // for the person, up to 120 bytes, may be empty
    std::vector<TrackRole> roles;              // a part of one of these roles may use the lane
    std::vector<std::string> drums;            // drum groups (drumGroupNames), each group in at most one lane
    std::vector<std::string> words;            // phrases that recognise a part by its name
    std::string color;                         // "#RRGGBB" or empty; for the person, a MIDI file holds no colour
    std::optional<std::pair<int, int>> range;  // lowest and highest key of the instrument
    std::vector<LaneKeyMap> noteMap;
    std::vector<LaneKeySwitch> keySwitches;
    bool operator==(const Lane&) const = default;
};

struct LaneLayout {
    std::string name;         // a-z 0-9 '-', 1..40
    std::string title;        // 1..80 bytes
    std::vector<Lane> lanes;  // in number order
    const Lane* find(int number) const;
    bool operator==(const LaneLayout&) const = default;
};

// kick, snare, hats, cymbals, toms, percussion: the groups a drum part is divided into.
const std::vector<std::string>& drumGroupNames();
std::string drumGroup(int key);  // the group of a General MIDI drum key; "percussion" for every other key

// "unknown role 'x' (allowed: drums, bass, ...)" for a role that a layout file or an option names wrongly.
std::string unknownLaneRole(const std::string& role);

// Every refusal has a "layout.*" code and names the lane and the field.
Status checkLayout(const LaneLayout& layout);
// Things that are allowed but probably not meant, one line each (a key switch inside the lane's range).
std::vector<std::string> layoutWarnings(const LaneLayout& layout);
Json layoutToJson(const LaneLayout& layout);
std::string layoutText(const LaneLayout& layout);  // the written form; parseLayout(layoutText(x)) == x
// Strict: unknown and missing fields are refused. layout.json = not JSON at all.
Result<LaneLayout> layoutFromJson(const Json& j);
Result<LaneLayout> parseLayout(const std::string& text);

std::vector<std::string> shippedLayoutNames();  // industrial-26, general-14
Result<LaneLayout> shippedLayout(const std::string& name);

// "C1", "F#2", "Eb3", "60" -> key 0..127 (middle C is C4 = 60).
std::optional<int> parseKey(const std::string& text);
// "C1-E5", "28-76".
std::optional<std::pair<int, int>> parseKeyRange(const std::string& text);
std::vector<std::string> nameWords(const std::string& text);  // lower-case words of letters and digits
bool sameWord(const std::string& a, const std::string& b);  // two words of nameWords; "bell" and "bells" are the same
bool phraseFits(const std::string& phrase, const std::string& name);  // all words of the phrase are in the name
std::string laneTrackName(int number, const std::string& name);  // "09 Picked bass"

}  // namespace mg::exporter
