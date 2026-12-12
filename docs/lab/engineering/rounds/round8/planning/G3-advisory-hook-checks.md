# G3 planning note: advisory hook checks (POP-01)

Status: static planning, no MG ids yet. Group G3, slot-5, branch round8/plan-g3-f19.
Source: round8-master-plan.md §3.3 POP-01, §3.4, §6 R8F13 ("hard vs advisory"), §6.2 R8F13-AC03, §10.1 ("advisory
hook checks"), §11 G3. Not a separate handle: it is the POP-01 slice that F19's pop recipe and F20's hook candidates
need, built on the F13 inspector seam. Code read at e2e2415c6.

## 1. Scope

POP-01: "Generate up to three 2-4 bar hooks using existing melody/motif strategies. Default declared vocal-like lead
range spans at most about 18 semitones, adjustable ... no claim this guarantees singability. Check actual bounds,
phrase/rhythm/contour/repetition and strong-beat chord tones using existing isStrongBeat/chord_snap and independent
theory diagnostics; intentional non-chord tones allowed and reported, no blanket rejection or forced snap. Reject
invalid/identical candidates, not unfamiliar ideas ... no catchiness score."

So the checks only describe and classify. Two classes:
- **Hard (reject the candidate)**: no notes; a note with duration <= 0 or outside the hook span; a pitch outside the
  user's *explicitly declared hard* range (R8F13-AC03); the same canonical notes as another candidate.
- **Advisory (report, never reject, never change notes)**: span wider than the declared soft range (default 18);
  strong-beat non-chord tones (listed with location); facts on rhythm, contour and repetition.

No combined number, no ranking, no "catchy" output.

## 2. Current-code facts (file:line)

- `include/midigenesis/generators/math.h:84` `isStrongBeat(ctx, t)` (beat 1, beat 3 in 4/4, beat 4 in 6/x; exact
  onset). `math.h:88` `snapStrongBeatsToChordTones` and `math.h:82` `chordSnapParam` (chord_snap 0..1, default 0).
  The checks must not snap; they only report.
- Lead strategies in pop: `motif_repetition` (`genre_profiles.cpp:353`); motif/phrase engines in
  `src/generators/motif_transforms.cpp`, `phrase_architecture.cpp`, `melody_search.cpp`, `melodic_expectation.cpp`.
- Existing metrics that overlap (do not duplicate): `melody.range_usage`, `melody.contour_variety`,
  `melody.motif_recurrence`, `melody.stepwise_ratio`, `harmony.chord_tone_ratio`, `harmony.accented_nct_resolution`
  (ids in `src/analysis/*.cpp`). These are whole-song normalized metrics, not located per-candidate findings.
- `include/midigenesis/core/validate.h:10-30` `Severity {Info, Warning, Error}` + `Diagnostic` +
  `validateComposition`: the existing hard checks for note bounds. `include/midigenesis/analysis/localization.h:44`
  located findings with advisory `suggestion`.
- `src/analysis/brief_adherence.cpp` is the F13 base ("extend existing brief_adherence and diagnostics, no duplicate
  metric framework").
- Candidate production and comparison already exist in `src/orchestration/variant_jobs.cpp` and the compare dock;
  the checks plug into them, they do not create candidates.

## 3. Proposed design

One pure function in mg_core, placed where F13 puts its inspector (expected `src/analysis/`), reusing F13's
hard/advisory/not-applicable finding type once it exists. Until then the shape is:

```cpp
namespace mg::analysis {
struct HookRequest {
    Tick spanStart, spanEnd;                 // half-open hook span, 2..4 bars
    int softLow = -1, softHigh = -1;         // declared soft range; -1 = none
    int softSpan = 18;                       // advisory span limit in semitones (adjustable)
    std::optional<std::pair<int,int>> hardRange;  // only when the user declared it hard
};
enum class FindingClass { Hard, Advisory, NotApplicable };
struct HookFinding { FindingClass cls; std::string code; Tick at = -1; int pitch = -1; std::string text; };
struct HookFacts {                           // descriptive, no score
    int lowest, highest, span;
    int notes, strongBeatOnsets, strongBeatChordTones;
    std::vector<int> intervals;              // successive semitone steps
    int directionChanges;                    // contour turns
    int longestExactRepeatBeats;             // repetition of the rhythm+interval cell
    std::string onsetPattern;                // per-step grid string, as patternString in rhythm_arrangement.cpp
};
struct HookReport { HookFacts facts; std::vector<HookFinding> findings; bool rejected; std::string digest; };
HookReport checkHook(const std::vector<Note>& hook, const gen::Context& ctx, const HookRequest& req);
// Marks later candidates whose digest equals an earlier one as hard hook.duplicate.
std::vector<HookReport> checkHookCandidates(const std::vector<std::vector<Note>>& hooks, const gen::Context& ctx,
                                            const HookRequest& req);
}
```

Finding codes (product-facing): hard `hook.empty`, `hook.bad_duration`, `hook.outside_span`, `hook.outside_hard_range`,
`hook.duplicate`; advisory `hook.span_wide`, `hook.outside_soft_range`, `hook.strong_beat_nct` (one per note, with tick
and pitch), `hook.no_chord` (NotApplicable when no chord sounds). Digest = SHA-256 of the canonical sorted
(start - spanStart, duration, pitch) list, so the same hook at another position still counts as identical; velocity is
excluded (open question Q2).

Surfaces: no new command in the first slice. The report is attached to hook candidates in the existing compare/variant
path (F20) and to the F46 evaluation operation for DEV experiments. A JSON form (`hookReportJson`) is shared by CLI
and MCP if a later feature exposes it.

## 4. File ownership

Owns: `include/midigenesis/analysis/hook_checks.h`, `src/analysis/hook_checks.cpp`,
`tests/core_standalone/hook_checks_check.cpp`, hand fixtures. Touches nothing in generators. If F13 lands its finding
type first, hook_checks uses it and owns no type of its own (coordinate with the F13 owner; F13 owns
`brief_adherence.*`).

## 5. Predecessors

F13 inspector seam (finding classes and location format), F07 fixture location, F08 shared helpers, F19 initial
interface (the recipe declares the lead soft range and span). Independent of F18.

## 6. Independent oracle and tests

Hand tables at 480 PPQ in C major, I-V-vi-IV one chord per bar, written by a reviewer who did not write the code. The
oracle computes strong beats from its own table (bar starts and beat 3), not from `isStrongBeat`, and chord tones from
literal pitch-class sets, not from `ChordEvent`:
- a 2-bar hook spanning 19 semitones: one advisory `hook.span_wide`, not rejected;
- a strong-beat F over C major: advisory `hook.strong_beat_nct` at that tick; the note is unchanged;
- intentional repeated cell: `longestExactRepeatBeats` as tabled, no finding;
- empty, zero-duration, note at spanEnd (half-open: outside), pitch over a declared hard range: each hard;
- three candidates where #3 equals #1 shifted by one bar: #3 `hook.duplicate`;
- no chord in the span: `hook.no_chord` NotApplicable, no strong-beat findings.
Mutation check: change one interior pitch with the same count and range; the digest and the tabled facts change.

## 7. Risks

- Drifting into a quality score: guarded by the type (no numeric total) and by review of every new code.
- Overlap with existing metrics: facts here are per candidate and located; whole-song metrics stay where they are.

## 8. Open questions (recommended default in bold)

- Q1 Default soft span: **18 semitones, advisory, adjustable per recipe**, as the plan says.
- Q2 Duplicate test ignores velocity: **yes**, and ignores absolute position; a transposed copy is not a duplicate.
- Q3 Where the code lives before F13 exists: **wait for F13's finding type** (no temporary type in the repo).
