#pragma once
// MG-3653 (owner decision 195, song factory item 1): the factory brief, the brief pool and the pool check, Qt-free.
// A typed request (profile, seed and any given fields) becomes a full mg.factory.brief/1; the fields it did not give
// are filled by a seeded rule (splitmix64, portable) in a fixed order and listed in `derived`. A pool
// (mg.factory.pool/1) is N briefs from one seed, with unique titles and no near-duplicate pockets. checkPool reports
// every problem with a brief number and a code. Lanes and modes come from the MG-3602 profiles (ai/brief.h). Nothing
// here sends, reads or writes a file.
// Contract: specs/3653-mg-3653-factory-brief/contracts/cli.md and data-model.md.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::factory {

inline constexpr const char* kBriefSchema = "mg.factory.brief/1";
inline constexpr const char* kPoolSchema = "mg.factory.pool/1";
inline constexpr int kMaxPoolCount = 1000;
inline constexpr int kRedraws = 64;
inline constexpr std::size_t kMaxText = 200;
inline constexpr const char* kNameGuardVersion = "names@1";

// The fill order of FR-004 (also the order of `derived`).
const std::vector<std::string>& fillOrder();  // metre swing tempo scale family front_lanes riff_grid hook form title surprise ending

struct HookNote {
    std::string note;  // "A3", "C#4"
    int steps = 2;     // sixteenth steps, 1-16
    bool operator==(const HookNote&) const = default;
};
struct Hook {
    std::string lane;  // a pitched lane of the profile
    std::vector<HookNote> notes;
    std::string top;   // a scale note with octave
    std::string text;  // imported briefs only (FR-014): the hook as written; notes and top stay empty
    bool operator==(const Hook&) const = default;
};
struct Section {
    std::string name;
    int bars = 8;
    bool operator==(const Section&) const = default;
};
struct Form {
    std::string density;  // sparse | medium | large
    std::vector<Section> sections;
    std::string text;  // imported briefs only (FR-014): the form as written; sections stay empty
    bool operator==(const Form&) const = default;
};

struct FactoryBrief {
    std::string profile;  // "funk@1"
    std::string origin = "request";  // request (built here) | imported (FR-014)
    int number = 0;       // pool row from 1; 0 for a single brief
    std::uint64_t seed = 0;
    std::string title;
    int tempo = 0;
    std::string metre;    // "4/4"
    // MG-4204: which tempo line the request text gets. 1: the felt tempo only (every brief stored without the field
    // `tempo_text`, for ever); 2: also the TEMPO number to write (every new brief in a compound metre).
    int tempoText = 1;
    int swing = 50;
    std::string tonic, mode;
    std::string family;
    std::vector<std::string> frontLanes;
    std::string riffGrid;
    Hook hook;
    Form form;
    std::string surprise, ending;
    std::vector<std::string> derived;
    std::string sha256;   // of the canonical JSON without this field
};

// A request: the profile, the seed and the fields the person gave (unset = derive).
struct BriefRequest {
    std::string profile;  // "funk", "funk@1", "industrial_metal@1"
    std::uint64_t seed = 0;
    int number = 0;
    std::optional<std::string> title, metre, tonic, mode, family, riffGrid, surprise, ending;
    std::optional<int> tempo, swing;
    std::optional<std::vector<std::string>> frontLanes;
    std::optional<Hook> hook;
    std::optional<Form> form;
};

// Errors: factory.profile (unknown profile), factory.brief_range (a given field out of range; the message names it).
Result<FactoryBrief> buildBrief(const BriefRequest& request);

Json briefToJson(const FactoryBrief& b, bool withHash = true);
std::string briefHash(const FactoryBrief& b);  // sha256 of briefToJson(b, false).dump()
// Errors: factory.pool_schema, factory.pool_missing (an absent or empty field; the message names it).
Result<FactoryBrief> briefFromJson(const Json& j);

// Parsers for the command-line forms (FR-013). Errors: factory.brief_range.
Result<Hook> parseHook(std::string_view text);   // "LANE:A3/2,C#4/2,E4/4^G4"
Result<Form> parseForm(std::string_view text);   // "medium:intro=4,verse=8,refrain=8"

// The per-brief seed of pool row n.
std::uint64_t poolBriefSeed(std::uint64_t poolSeed, int number);

struct Pool {
    std::string profile;
    std::uint64_t seed = 0;
    std::vector<FactoryBrief> briefs;
    std::string sha256;
};
// Errors: factory.profile, factory.pool_range (count outside 1-1000), factory.pool_exhausted.
Result<Pool> makePool(std::string_view profile, int count, std::uint64_t seed);
Json poolToJson(const Pool& p);  // with the pool's sha256

struct Problem {
    int number = 0;  // 0: the pool itself
    std::string code;
    std::string detail;
    bool operator==(const Problem&) const = default;
};
// Every problem of a pool document (FR-008, FR-009), in brief order.
std::vector<Problem> checkPool(const Json& pool);
// The range problems of one brief (FR-002); empty when it is in range.
std::vector<std::string> rangeProblems(const FactoryBrief& b);
// FR-015: the guard list's hits in a brief's texts ("title: names an artist or record (...)"); empty when none.
std::vector<std::string> nameProblems(const FactoryBrief& b);
// FR-014: a 13-column tab-separated pool (header line first) as mg.factory.pool/1 with origin "imported".
// Errors: factory.profile, factory.import (header, column count or a field that cannot be read; the line is named).
Result<Pool> importPool(std::string_view tsv, std::string_view profile);
// FR-009: hit steps of a grid and the near-duplicate rule.
bool nearPockets(std::string_view a, std::string_view b);

// Shared with the prompt sheet (MG-3654): the spelled scale (one letter per degree, single sharps or flats; empty
// when the tonic or mode is unknown or would need a double accidental), the MIDI pitch of a note name (C4 = 60,
// octave 1-7) and the sixteenth steps of one bar of a metre "N/D" (0 when malformed).
std::vector<std::string> spelledScaleOf(const std::string& tonic, const std::string& mode);
std::optional<int> notePitchOf(std::string_view note);
int stepsPerBar(std::string_view metre);

// MG-4204: a metre "N/8" with N a multiple of 3 from 6 up. Its beat is a dotted quarter, so a felt tempo is written as
// 1.5 times itself (writtenTempo, halves up) on a TEMPO line, which counts quarters.
bool isCompoundMetre(std::string_view metre);
int writtenTempo(int feltTempo);
// The compound briefs of a pool document whose requests give the felt tempo only (tempo text 1).
int oldTempoTexts(const Json& pool);

}  // namespace mg::factory
