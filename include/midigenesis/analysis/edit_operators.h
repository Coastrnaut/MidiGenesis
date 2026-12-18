#pragma once
// MG-3706 (FR-019..FR-021, research.md R2-R4; MG-3707 reuses it): the damaging-edit operators C0-C10 of research-lakh.md
// section 3.5 on the lead lane of a Standard MIDI File, and the variant list writer behind `studio range variants`.
//
// The lead lane is one (chunk, channel) unit: in a format 0 file one channel of the single chunk. It is chosen by MG-3704's
// shared rule `mg3706-highest-median-30pct-v1` (analysis/lead_lane_rule.h, leadLaneByRule) over a song with one track per
// (chunk, channel) that holds notes, channel 10 (index 9) as drums, and the file's meter map; or named by a lead map line
// (the importer's track name: the chunk's name, with " chN" when the chunk holds more than one channel).
// Operators (R3 readings where research is silent):
//   C0  identity (the file as read and rewritten);
//   C1  the lane moved one octave, up or down by one draw; notes that would leave 0..127 kept;
//   C2  the lane's distinct pitch classes permuted (Fisher-Yates), octave kept; out-of-range results kept;
//   C3  every lane velocity 127;          C4  every lane velocity the lane's minimum;
//   C5  the lane silenced (its notes removed);
//   C6  every lane note one tick earlier or later (one draw); a note at tick 0 moving earlier is kept;
//   C7  the lane's notes with an onset in the 4 bars from the bar of its first note removed (the file's meter map);
//   C8  each note to a random pitch within +-7 (not its own) whose pitch class sounds in another pitched non-drum lane at
//       its onset (onset <= t < offset); none -> kept;
//   C9  velocities <= P5 lowered by 10 and >= P95 raised by 10 (type-7 quantiles of the lane), clamped 1..127; a note
//       meeting both (P5 = P95) is kept;
//   C10 the lane shifted by round-half-away-from-zero((G - m) / 2), G the genre's lead median pitch, m the lane median
//       (type 7); notes leaving 0..127 kept.
// Draws (R2): block i = sha256("mg3706|<file sha256>|<op>|<seed>|" + i), read as four big-endian 64-bit words; a choice
// of k uses rejection sampling below the largest multiple of k; a permutation is Fisher-Yates with that choice.
// A variant is eligible when the operator changed at least one note. Every variant (C0 included) is written by the same
// writer (midi::writeSmf), so events outside the lane keep their order and values. Qt-free, deterministic.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kRangeVariantsSchema = "mg.range_variants/1";
inline constexpr int kEditOperatorCount = 11;  // C0..C10

// "C0".."C10" -> 0..10; anything else nullopt.
std::optional<int> parseEditOperator(std::string_view name);
std::string editOperatorName(int op);

// The counter-based generator of R2.
class CounterDraws {
public:
    CounterDraws(std::string fileSha256, int op, int seed);
    std::uint64_t word();
    std::uint64_t choice(std::uint64_t k);  // 0..k-1, k >= 1
private:
    std::string prefix_;
    std::uint64_t block_ = 0;
    std::vector<std::uint64_t> words_;
    std::size_t next_ = 0;
};

struct LeadLaneUnit {
    std::size_t chunk = 0;
    int channel = 0;  // 0..15
    double medianPitch = 0.0;
    std::string name;  // the importer's track name of the unit
    bool operator==(const LeadLaneUnit& o) const { return chunk == o.chunk && channel == o.channel; }
};

struct VariantResult {
    std::string status = "ok";  // ok | failed | no_lead
    std::optional<LeadLaneUnit> lane;
    int changedNotes = 0;
    bool eligible = false;
    std::vector<std::uint8_t> bytes;  // the variant (empty unless ok)
    std::string message;
};

struct VariantOptions {
    std::optional<std::string> leadTrackName;  // from a lead map; else the declared rule
    std::optional<double> genreMedian;         // G, required by C10
};

// The lead lane of a file by the declared rule (or by name); nullopt with `why` when there is none.
std::optional<LeadLaneUnit> leadLaneOfSmf(const std::vector<std::uint8_t>& smf, const VariantOptions& options, std::string* why = nullptr);

// One variant of `smf` (file sha256 `sha256`). C10 without a genre median fails with message "C10 needs --genre-median".
VariantResult makeVariant(const std::vector<std::uint8_t>& smf, const std::string& sha256, int op, int seed, const VariantOptions& options);

struct VariantRow {
    std::string sourceSha256;
    int op = 0;
    int seed = 0;
    VariantResult result;
    std::string variantSha256;  // of result.bytes when ok
};

struct VariantBatch {
    std::vector<std::string> paths;                      // source files
    std::map<std::string, std::string> leadNames;         // path -> track name (lead map)
    std::vector<int> ops;
    std::vector<int> seeds;
    std::optional<double> genreMedian;
    int jobs = 1;
};

// Every (source, op, seed) variant; rows sorted by source sha256, op index, seed. A source read twice (same sha256)
// gives its rows once. A source that cannot be read gives one failed row per (op, seed) with an empty sha256 cell
// replaced by "unreadable:<n>" (n = its list position).
std::vector<VariantRow> makeVariants(const VariantBatch& batch);

// variants.tsv: header comment lines (schema, R2, R3, lead rule, G), the column line, then one line per row:
// source_sha256, op, seed, lane ("<chunk>:<channel>" or empty), status, changed_notes, eligible (0|1), variant_sha256,
// message.
std::string variantsTable(const std::vector<VariantRow>& rows, const std::optional<double>& genreMedian);

}  // namespace mg::analysis
