#pragma once
// MGL plan lint (MG-619, research EP-24). Contract: specs/619-mg-619-mgl-plan-lint/contracts/lint.md.
// Deterministic checks an author (person, Claude, Qwen) can run before compiling: role gate ranges and engine register
// minimums against REGISTERs, one sustained harmony part per band per section, theme length against the harmony loop and
// the section, bar sums and bar-line crossings, THEME strong beats against the plan's chords, duplicate names and the MIDI
// channel budget. Every finding carries a stable rule id, severity, location, message and fix hint. The lint reads the
// plan only: it never changes it, stores nothing and runs no compile (engines are probed with the catalogue fixture input
// to measure their register minimum and how many notes they keep sounding). Part of mg_core: no Qt, no I/O, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

inline constexpr std::size_t kMaxLintFindings = 100;
// A harmony part counts as sustained when its engine keeps at least this many notes sounding on average (total note time
// over the probe span, catalogue fixture input). Measured on the pilot P0 engines (research.md): pads 3.7-4.3, comp_comping
// 1.36, comp_broken 0.96 (both collided with a pad in P0), comp_ostinato 0.57 (shared a band with a pad at 0.07 collisions).
inline constexpr double kSustainedPolyphony = 0.75;
// Two registers share a band when they overlap by more than this share of the narrower one.
inline constexpr double kBandOverlapShare = 0.5;

// Stable rule ids (in this order): lint.names.duplicate, lint.channels.budget, lint.range.role_gate,
// lint.register.engine_minimum, lint.register.missing, lint.band.sustained_overlap, lint.theme.bar_sum,
// lint.theme.barline_crossing, lint.theme.loop_length, lint.theme.section_length, lint.theme.strong_beat_chord,
// lint.directive.no_effect (MG-637: the validator's mgl.compile.no_effect warnings).
const std::vector<std::string>& lintRules();

struct LintFinding {
    std::string rule;                     // one of lintRules(), lint.theme.key_mismatch (MG-3760) or lint.too_many_findings
    Severity severity = Severity::Warning;  // Error or Warning
    SourceLocation location;              // text input: line/column of the statement; 0 when unknown
    std::string path;                     // plan JSON pointer of the statement ("/tracks/3")
    std::string message;
    std::string hint;                     // concrete fix
    std::string track, section, theme;    // subjects (empty when not applicable)
    bool tooLow = false;                  // lint.range.role_gate: the part goes below the lower end of the range
    bool operator==(const LintFinding&) const = default;
};

struct LintReport {
    std::vector<LintFinding> findings;                         // ordered by line, rule, message; bounded
    std::vector<std::string> rulesRun;
    std::vector<std::pair<std::string, std::string>> rulesSkipped;  // rule id, reason
    std::size_t errors() const;
    std::size_t warnings() const;
    bool ok() const { return errors() == 0; }
};

struct LintOptions {
    const gen::GeneratorRegistry* registry = nullptr;  // null = gen::GeneratorRegistry::builtin()
    // MG-3793: also report every engine cell (track x section) whose engine refuses its input, as errors
    // lint.engine.precondition. Compiles the plan once (seed 1, engine fallback on) when the generator-free stages pass
    // within the compile limits; nothing of that compile is kept. Off by default: only the CLI `mgl validate --lint` and
    // MCP `mgl.lint` ask for it. The rule is listed in rulesRun only when it reports (lintRules() is unchanged).
    bool engineCells = false;
};

// Lints a parsed plan (it need not be semantically valid: rules that need a valid timeline, harmony or arrangement are
// skipped and listed in rulesSkipped). Deterministic; never modifies `doc`.
LintReport lintPlan(const Document& doc, const LintOptions& options = {});

// "<line>:<col>: warning lint.theme.bar_sum: message (fix: hint)".
std::string formatLintFinding(const LintFinding& f);
// {"ok","errors","warnings","findings":[{rule,severity,line,column,path,message,hint,track,section,theme}],
//  "rulesRun":[...],"rulesSkipped":[{rule,reason}]}
Json lintReportJson(const LintReport& r);

// What the lint measured about an engine for a role and register (exposed for tests and tools).
struct EngineProbe {
    bool known = false;               // registered and runnable
    bool registerFeasible = true;     // the engine accepted the register
    std::optional<int> minimumSpan;   // smallest span (semitones) it accepts from the register's low end, when infeasible
    std::string failure;              // engine refusal "[code] message" when infeasible
    double meanHoldQuarters = 0.0;    // mean note duration in quarter notes (when feasible and it produced notes)
    double meanPolyphony = 0.0;       // sounding notes on average over the probe span (total note time / span)
};
EngineProbe probeEngine(const std::string& engine, TrackRole role, int low, int high, const gen::GeneratorRegistry& registry);

}  // namespace mg::mgl
