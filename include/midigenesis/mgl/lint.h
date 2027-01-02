#pragma once
// MGL plan lint (MG-619, research EP-24). Contract: specs/619-mg-619-mgl-plan-lint/contracts/lint.md.
// Deterministic checks an author (person, Claude, Qwen) can run before compiling: role gate ranges and engine register
// minimums against REGISTERs, one sustained harmony part per band per section, theme length against the harmony loop and
// the section, bar sums and bar-line crossings, THEME strong beats against the plan's chords, duplicate names and the MIDI
// channel budget. Every finding carries a stable rule id, severity, location, message and fix hint. The lint reads the
// plan only: it never changes it, stores nothing and runs no compile (engines are probed with the catalogue fixture input
// to measure their register minimum and how many notes they keep sounding). Part of mg_core: no Qt, no I/O, no network.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <tuple>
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
    std::string cause;                    // MG-1976: lint.engine.precondition only: section_length | chords | other
    std::optional<WarningPlace> place;    // MG-4024: see diagnostic.h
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
    // MG-4837: the same compile also gives a warning lint.harmony.cadence_not_realised for each CADENCE no track realises.
    bool engineCells = false;
};

// Lints a parsed plan (it need not be semantically valid: rules that need a valid timeline, harmony or arrangement are
// skipped and listed in rulesSkipped). Deterministic; never modifies `doc`.
LintReport lintPlan(const Document& doc, const LintOptions& options = {});

// "<line>:<col>: warning lint.theme.bar_sum: message (fix: hint)".
std::string formatLintFinding(const LintFinding& f);
// {"ok","errors","warnings","findings":[{rule,severity,line,column,path,message,hint,track,section,theme[,place]}],
//  "rulesRun":[...],"rulesSkipped":[{rule,reason}]}
Json lintReportJson(const LintReport& r);

// MG-4121, MG-5331: the errors of the plan check (mgl::checkPlan) that `r` has no finding for with the same code, line and column,
// each once and in the check's order. The pointers are into `check`.
std::vector<const Diagnostic*> checkErrorsNotInLint(const LintReport& r, const std::vector<Diagnostic>& check);
// Adds them to lintReportJson(r): each is an error finding after the lint's own, `errors` counts them all and `ok` is false when
// there is one. The list of findings keeps its limit (kMaxLintFindings and one more line).
void addCheckErrors(Json& report, const std::vector<const Diagnostic*>& errors);
// MG-4674: only the list of findings, after the ones it has and within its limit; no count and no `ok` changes.
void addDiagnosticFindings(Json& report, const std::vector<const Diagnostic*>& diagnostics);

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

// MG-1972 (contract specs/1972-mg-1972-mgl-plan-and-diagnostics-system-guard-part-2-of--part-6/contracts): whether an
// engine plays a REGISTER and, when it refuses it, the first engine of the role that does: gen::fallbackChain(role),
// then the registry's engines of that role in catalogue order, the requested engine and duplicates skipped. `fit` is
// set only when the engine refuses and a candidate's own probe is feasible. Probes are kept in `cache`, keyed by
// (engine, role, low, high), so one validation probes each cell once.
using ProbeCache = std::map<std::tuple<std::string, int, int, int>, EngineProbe>;
struct RegisterFit {
    std::string engine;
    TrackRole role = TrackRole::Lead;
    int low = 0, high = 0;
    bool known = false;               // the engine is registered and the probe said something about the register
    bool feasible = true;
    std::optional<int> minimumSpan;   // when infeasible: the narrowest span it accepts from `low`
    std::optional<std::string> fit;   // when infeasible: an engine of the role that plays low..high
};
RegisterFit registerFit(const std::string& engine, TrackRole role, int low, int high, const gen::GeneratorRegistry& registry, ProbeCache& cache);
// "; or use <fit>, which works in <lo>..<hi>" or "; no built-in engine of role <role> works in <lo>..<hi>".
std::string registerFitSentence(const RegisterFit& f);
// The mgl.sem.register_engine_fit message: "engine <e> cannot play track '<t>' in REGISTER <lo>..<hi> (<n> semitones);
// it needs at least <m> semitones, e.g. <lo>..<lo+m>" followed by registerFitSentence.
std::string registerFitMessage(const std::string& track, const RegisterFit& f);
inline constexpr const char* kRegisterEngineFitCode = "mgl.sem.register_engine_fit";

}  // namespace mg::mgl
