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
#include "midigenesis/mgl/occurrences.h"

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
    // MG-3716 amendment 001 (owner decisions 301/302): a lane-section may always change by this many notes, so the
    // allowance is max(share x parent count + slack, floor). The rules version default is 1 note; 0 is the literal
    // 15 percent band (rules key note_count_floor, or `target check --note-count-floor 0`).
    int noteCountFloor = 1;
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
    std::vector<std::string> warnings;     // MG-4253: chart::filledRowWarnings; shown beside the verdict, no gate counts them
    // MG-3718: the exported notes by position (from the SMF) and its ticks per quarter; for a chart its text and dialect,
    // to rebuild its own occurrence sidecar when a hook definition names it.
    std::vector<chart::PositionNote> positions;
    int ppq = 0;
    std::string chartText;
    chart::Dialect dialect{};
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
    std::string hookLead;              // MG-3718: "hook": {"lead": LANE, "ids": [logical ids of v1's sidecar]}
    std::vector<std::string> hookIds;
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
// MG-3721: per lane name, the out-of-range notes of one song and the largest margin (semitones past the bound a note
// breaks), under the range family's bounds; tracks sharing a name are summed. nullopt when range is not configured.
struct LaneRange {
    int notes = 0;
    int margin = 0;
};
std::optional<std::map<std::string, LaneRange>> rangeByLane(const SongInput& song, const Rules& rules);
// MG-3722 (owner decision 302; research §18.4 and P3): the range check's bounds by General MIDI program (0-based),
// with the cited sources in specs/3722-mg-3722-instrument-range-bounds/spec.md. family: keyboard, guitar, bass,
// strings, voice, brass, winds, synth or other; open = no bound. industrialLead widens guitar to 91.
struct RangeFamily {
    std::string family;
    bool open = false;
    int low = 0, high = 127;
};
RangeFamily rangeFamilyFor(int program, bool industrialLead);
// One non-drum lane (file order) under the range check: program after the rules override, role word, family, bounds,
// note counts, largest margin, whether the role word names the program's family, and diagnostic = margin above 12.
struct LaneReport {
    std::string name, role;
    int program = 0;
    RangeFamily range;
    int notes = 0, outOfRange = 0, margin = 0;
    bool roleAgrees = true, diagnostic = false;
};
std::vector<LaneReport> laneReports(const SongInput& song, const Rules& rules);
// Located faults of one song. `hook` is an MG-3687 lock-check record (only for v4 of a check; nullptr otherwise).
Faults locateFaults(const SongInput& song, const Rules& rules, const Plan& plan, const Json* hook);

struct CheckInputs {
    Plan plan;
    std::string planSha256, hookSha256;
    std::optional<Json> hook;
    // MG-3718 (research 16a): the v1 hook notes measured directly against v4 by lane, onset and duration when no
    // lock-check record is given; hookSource names where they came from (plan or lock), hookLockSha256 the lock file.
    std::optional<std::vector<chart::PositionNote>> hookNotes;
    std::string hookSource, hookLockSha256;
    std::string genreSource = "rules";  // where the genre came from: option, chart or rules
};
// The parent-relative edit gates of one edit (definition section 4; amendment 1 item 3: every operator application is
// an edit of its pre-edit parent): hook (with in.hook), gate_term (parent-relative, amendment 3), note_count, register, chord_track, lanes, onset_shift,
// fault_rise and velocity_only (hook only with a record or hook notes; editGates never requires it). Returns {zero: bool, reasons: [failed names], gate: [rows in gateReasons() order, the
// song-level reasons not_measured]}. Used by checkTarget and callable by the section 9 harness.
Json editGates(const SongInput& parent, const SongInput& child, const Rules& rules, const CheckInputs& in = {});
// MG-3718: the v1 hook notes named by logical ids of v1's own (no-lineage) occurrence sidecar, all in `lead`; or by an
// MG-3687 lock, which must be over that sidecar (sidecar_sha256). Refusal target.hook.invalid (v1 not a chart, an id
// not in v1, a lock over another sidecar, a malformed lock).
Result<std::vector<chart::PositionNote>> hookFromIds(const SongInput& v1, const std::string& lead, const std::vector<std::string>& ids);
Result<std::vector<chart::PositionNote>> hookFromLock(const SongInput& v1, const Json& lock);
// mg.target.check/1 (verdict PASS when v4's CHART >= threshold). The hook gate (MG-3718, research 16a) never passes
// unmeasured: with a lock-check record it reads the record; else with hook notes it matches them against v4 by lane,
// onset and duration (a missing or re-pitched hook note fails); else it fails with "hook not measured".
Json checkTarget(const SongInput& v1, const SongInput& v4, const Rules& rules, const CheckInputs& in);
// mg.target.score/1 for one song (only the gate reasons that need no parent).
Json scoreTarget(const SongInput& song, const Rules& rules, const CheckInputs& in);

}  // namespace mg::analysis::target
