#pragma once
// MG-3715 (owner decisions 268, 270 and 271): the graded CHART and the v4 per-title pass check, built from the frozen
// definition "CHART v2" (research-chart2.md, sha256 541ce0f6a1e7802eb766a975e4b8648a24cde14e66997b0dd612702ae2955bd6 with
// amendment 1; sections 1-6 unchanged from eb471d314ee2b8f7adc4827a8369f7c7313c22d314e90c06d43b2967ff3afb5c). An unstable
// term (amendment 1: C0 noise above 10% of its graded span) is written into the genre file with role "gate".
//   CHART = GATE x GRADED. GRADED = the mean of the six fixed families that have a known graded term; a family's score
//   is the mean of its known graded terms. A lower-side term scores 0 at P5 rising to 1 at P75 (flat above), an
//   upper-side term 0 at P95 rising to 1 at P25 (flat below), and a score under 0.5 counts as 0. Genre-character terms
//   (role "gate" in the genre's file) are one-sided P5/P95 gates. GATE is 0 when any reason fails (each listed): range,
//   parse, hook, gate term; and for a v4 against its v1 parent: note counts, register, chord track, lanes, onset shifts,
//   fault-family rise, velocity-only change. PASS when v4's CHART >= the file's threshold.
// Every genre number (terms, sides, families, roles, percentiles, aliases) comes from the genre's rules file
// (mg.target.chart/1); nothing genre-specific is in the code and nothing is computed from any corpus here. Values are
// the per-song values of `midigenesis analyze --all`; a chart is measured as its exported MIDI. Qt-free, network-free,
// deterministic. Spec: specs/3715-mg-3715-v4-fault-target.
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/chart.h"

namespace mg::analysis::target {

inline constexpr const char* kRulesSchema = "mg.target.chart/1";
inline constexpr const char* kPlanSchema = "mg.target.plan/1";
inline constexpr const char* kCheckSchema = "mg.target.check/1";
inline constexpr const char* kScoreSchema = "mg.target.score/1";
inline constexpr const char* kLockCheckSchema = "mg.chart.lock-check/1";
// Amendment 3 (attempt 2): gate terms parent-relative, 8-bar blocks without a section map, role "removed".
inline constexpr const char* kDefinitionSha256 = "83210b00df0e9850e4e87448294e5535be8675d756a22f6fb9a64b70a57bf515";
// Amendment 1 (unstable terms as gates, dropped families, edit gates on (parent, child)).
inline constexpr const char* kDefinitionSha256Amendment1 = "541ce0f6a1e7802eb766a975e4b8648a24cde14e66997b0dd612702ae2955bd6";
// The first frozen text (sections 1-6, unchanged by amendment 1); a rules file may name either.
inline constexpr const char* kDefinitionSha256Base = "eb471d314ee2b8f7adc4827a8369f7c7313c22d314e90c06d43b2967ff3afb5c";

struct Term {
    std::string metric, family;
    bool upper = false;
    bool gate = false;  // role "gate": a genre-character one-sided P5/P95 gate, never graded
    double p5 = 0, p25 = 0, p75 = 0, p95 = 0;
    std::vector<std::string> standsFor;  // clustered members this term counts for (resolved offline, report only)
};
struct GateLimits {
    double registerSemitones = 5;
    double noteCountShare = 0.15;
    int noteCountSlack = 1;
    double onsetToleranceQuarters = 0.125;  // a thirty-second note
};
struct LaneRule {
    std::string name, cls, role;
    int program = -1;
};
struct ProgramRule {
    int from = 0, to = 127;
    std::string cls;
};
struct Rules {
    std::string id, version, genre, provenance, sha256;
    std::map<std::string, std::string> aliases;  // a genre name -> this file's genre (e.g. funk -> rnb)
    double threshold = 0.9;
    std::vector<Term> terms;
    std::vector<std::string> removed;  // role "removed": listed in every report, never scored or gated
    GateLimits gate;
    std::vector<LaneRule> lanes;
    std::vector<ProgramRule> programs;
    std::map<std::string, Json> faultFamilies;  // configured located fault families and their parameters
    bool has(const std::string& family) const { return faultFamilies.count(family) != 0; }
};
// The six CHART families of the definition, in report order.
const std::vector<std::string>& chartFamilies();
// Every located fault family a rules file may configure, in report order.
const std::vector<std::string>& familyNames();
// Every gate reason, in report order (codes chart.gate.<reason>).
const std::vector<std::string>& gateReasons();
// Refusal target.rules.invalid naming the problem.
Result<Rules> parseRules(const std::string& text);
// The genre a name stands for under the file's alias table; target.rules.genre_mismatch when it is not the file's genre.
Result<std::string> resolveGenre(const Rules& rules, const std::string& name);
// 0..1 before the 0.5 floor, exact 0 at or past the bad bound and exact 1 at or past the good bound.
double termScore(const Term& t, double value);
// The graded score: termScore, with a score under 0.5 counted as 0.
double gradedScore(const Term& t, double value);

struct SectionSpan {
    std::string name;
    int firstBar = 0;  // from 0
    int bars = 0;
};
struct SongInput {
    std::string kind;  // chart | midi
    std::string sha256;
    Composition song;  // as `analyze` reads the (exported) MIDI file; metrics are computed on it
    std::vector<SectionSpan> sections;
    std::vector<ChordEvent> chords;
    std::vector<std::string> chordTrack;   // chart: "<section>:<CHORDS line>"; MIDI: "<start>:<length>:<symbol>"
    std::vector<std::string> parseErrors;  // chart error diagnostics, "<code>@<line>"
};
// target.input.not_built when the chart cannot be built.
Result<SongInput> loadChartInput(const std::string& bytes, chart::Dialect dialect);
// target.input.unreadable when the MIDI file cannot be read.
Result<SongInput> loadMidiInput(const std::string& bytes);

struct TermValue {
    double value = 0;
    bool unknown = true;
};
// The values `analyze --all` prints: the registry values, then the baseline (legacy v1) entries over them.
std::map<std::string, TermValue> metricValues(const Composition& song);

struct Plan {
    std::set<std::string> stabLanes;
    std::vector<Json> modalSections;  // section numbers from 1, or names
};
Result<Plan> parsePlan(const std::string& text);  // target.plan.invalid
Status checkLockRecord(const Json& record);        // target.hook.invalid

struct Fault {
    std::string family;
    int bar = 0;  // from 0; -1 = song level
    std::vector<std::string> lanes;
    std::string detail;
};
struct Faults {
    std::map<std::string, std::optional<int>> counts;  // null when the family is not configured (or hook without record)
    std::vector<Fault> list;
};
// The lane class of a track under the rules (drums, bass, comping, sustained, horn, lead, other).
std::string laneClass(const Rules& rules, const Track& track);
// Located faults of one song. `hook` is an MG-3687 lock-check record (only for v4 of a check; nullptr otherwise).
Faults locateFaults(const SongInput& song, const Rules& rules, const Plan& plan, const Json* hook);

struct CheckInputs {
    Plan plan;
    std::string planSha256, hookSha256;
    std::optional<Json> hook;
    std::string genreSource = "rules";  // where the genre came from: option, chart or rules
};
// The parent-relative edit gates of one edit (definition section 4; amendment 1 item 3: every operator application is
// an edit of its pre-edit parent): hook (with in.hook), gate_term (parent-relative, amendment 3), note_count, register, chord_track, lanes, onset_shift,
// fault_rise and velocity_only. Returns {zero: bool, reasons: [failed names], gate: [rows in gateReasons() order, the
// song-level reasons not_measured]}. Used by checkTarget and callable by the section 9 harness.
Json editGates(const SongInput& parent, const SongInput& child, const Rules& rules, const CheckInputs& in = {});
// mg.target.check/1 (verdict PASS when v4's CHART >= threshold).
Json checkTarget(const SongInput& v1, const SongInput& v4, const Rules& rules, const CheckInputs& in);
// mg.target.score/1 for one song (only the gate reasons that need no parent).
Json scoreTarget(const SongInput& song, const Rules& rules, const CheckInputs& in);

}  // namespace mg::analysis::target
