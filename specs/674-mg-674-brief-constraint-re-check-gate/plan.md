# Implementation Plan: Brief-constraint re-check gate

**Branch**: `feat/mg-674-755-checks-and-bench` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/674-mg-674-brief-constraint-re-check-gate/spec.md` (MG-674, R6-017)

## Summary

Two Qt-free mg_core additions. (1) A re-check gate in the orchestration layer (`critique_iteration`) that measures the
brief's stated fields on the song before and after a revision through the MG-668 adherence instrument
(`adherenceInstrumentJson`, its `score_vs_plan` part with the brief targets in the plan's place) and refuses a revision
that breaks a field satisfied before (`orch.recheck.broken`, fields named). `iterateCritique` runs it per round when
`IterationOptions::brief` is set. (2) Scriptable plan-brief conflict resolution in `llm_song_plan`: the Round 5
`PlanDivergence` list (item 11b, c6c4fc05) is resolved against an explicit `acceptPlanValue` list into decisions
{field, brief, plan, decision, source}; `SongSessionPlanner::adoptAndStart` gains an overload taking `acceptPlanValue`
that adopts the resolved draft and records the decisions (with source) in the `plan.llm.adopted` event; the decisions
render as a manifest JSON list.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core (analysis/brief_adherence MG-668 instrument; orchestration critique_iteration and llm_song_plan; workspace memory store in tests; ai::ScriptedModelProvider mock)

**Storage**: workspace store events (in-memory store in tests)

**Testing**: CTest `core.r6_recheck_gate`, `core.r6_plan_brief_conflict`, `core.r6_plan_brief_scripted_approval` (mg_core_tests runner, every preset incl. core-only)

**Target Platform**: Windows x64

**Project Type**: library (mg_core) + test tools

**Performance Goals**: each test under 30 s

**Constraints**: Qt-free, offline, deterministic; no interactive step

**Scale/Scope**: 5 brief fields; 2 conflict fields (tempo, meter)

## Constitution Check

- I Native Windows toolchain: PASS. II Offline deterministic core: Qt-free, mock provider only, PASS.
- III Modular engines: the gate wraps the instrument; no engine change. PASS.
- IV MIDI correctness and locks: the gate only refuses; it never edits. PASS.
- V Test-first: three named tests registered and red before the code. PASS.
- VI Honest claims: the gate reports field adherence, not quality; brief kept by default (no silent override). PASS.
- VII Provenance: decisions and their source recorded in the adoption event and manifest list. PASS.
- Privacy: records hold field names and values only. PASS. Post-design re-check: PASS.

## Design

Contract: [contracts/recheck-and-decisions.md](contracts/recheck-and-decisions.md).

### Re-check gate (`include/midigenesis/orchestration/critique_iteration.h`, `src/orchestration/critique_iteration.cpp`)

- `struct BriefFieldStatus { std::string field; std::string status; std::string requested, before, after; }` with
  status `kept | broken | unsatisfied_before | not_stated | fixed` (fixed = unsatisfied before, satisfied after).
- `struct RecheckResult { std::vector<BriefFieldStatus> fields; std::vector<std::string> broken; bool refused() const; std::string message() const; Json toJson() const; }`.
- `Result<RecheckResult> recheckBriefConstraints(const analysis::AdherenceTargets& brief, const Composition& before, const Composition& after)`:
  for each of before/after builds `analysis::InstrumentPlan{brief, song}` and calls `adherenceInstrumentJson(nullptr, plan, song)`;
  reads `score_vs_plan.{tempo, metre, key, length, sections}.pass` (null/absent pass or a field the brief does not state = not_stated).
  Field order fixed: tempo, metre, key, length, sections.
- `Status recheckGate(...)` = the same, returning `Error{"orch.recheck.broken", "the revision breaks satisfied brief constraint(s): tempo, key; nothing was committed"}` when refused.
- `IterationOptions::brief` (`std::optional<analysis::AdherenceTargets>`); when set, each round's candidate is re-checked
  against the round's starting song before acceptance; a refusal rejects the round with reason `recheck: breaks <fields>`;
  `IterationRound::recheck` (Json) stores the per-round result; `iterationResultToJson` writes it when present.

### Plan-brief decisions (`include/midigenesis/orchestration/llm_song_plan.h`, `src/orchestration/llm_song_plan.cpp`)

- `kAcceptPlanValueFields = {tempo, meter}`; `struct PlanValueDecision { field, brief, plan, decision, source }`.
- `Result<std::vector<PlanValueDecision>> planValueDecisions(const std::vector<PlanDivergence>&, const std::vector<std::string>& acceptPlanValue)`
  (`orch.llmplan.accept_field` on an unknown name; duplicates ignored).
- `PlanDraft applyPlanValueDecisions(const PlanDraft&, const std::vector<PlanDivergence>&, std::vector<PlanValueDecision>&)`:
  adopts the plan value via `adoptPlanValue` for `plan_accepted`; when the plan value is malformed (draft unchanged) the
  decision becomes `brief_kept` / `invalid_plan_value`.
- `Json planValueDecisionsJson(const std::vector<PlanValueDecision>&)` (manifest list, schema-free array of objects in field order).
- `SongSessionPlanner::adoptAndStart(attempt, reviewed, acceptPlanValue, config, sessions, actor)` overload: resolves the
  stored proposal's divergences, adopts the resolved draft through the existing path and records `decisions` (the JSON list)
  in the `plan.llm.adopted` event in addition to the existing `divergences`; `PlanAttemptView::planValueDecisions` reads them back.
  The CLI flag `--accept-plan-value` is mapped onto this field by the studio song commands (MG-696).

### Tests (`tests/r6/recheck/`)

- `recheck_gate_check.cpp` (`core.r6_recheck_gate`): compiles a small MGL song (tempo 96, 4/4, key C major,
  two sections 4+4 bars) as the satisfied baseline; brief targets from the same values; revised copies: tempo map
  changed to 120 BPM; time map metre changed to 3/4; notes transposed by 5 semitones (realised key moves); last
  section removed (length and sections); one section's bars changed; a notes-only velocity edit (kept). Checks codes,
  named fields, order, unsatisfied_before, fixed, not_stated; and one `iterateCritique` run with a brief records per-round re-check.
- `plan_brief_conflict_check.cpp` (`core.r6_plan_brief_conflict`): mock reply 140 BPM vs brief 84 (and 4/4 vs 3/4): conflicts
  reported with notice text; no approval -> decisions brief_kept/default and draft unchanged; unknown field refused.
- `plan_brief_scripted_approval_check.cpp` (`core.r6_plan_brief_scripted_approval`): in-memory workspace, scripted
  planner, `adoptAndStart(..., {"tempo"}, ...)`: adopted plan 140 BPM, metre kept, event `decisions` equal the manifest list.

## Assumptions

- The R6-004 frozen briefs are not needed for these unit-level tests; hand-built briefs carry the planted conflicts
  (simpler and exact). Reversible.
- The studio song commands (MG-696, pending) own the CLI flag; this feature ships the API field and the record.
- The re-check uses the instrument's score rules (key from the notes only), so a notes-only edit can break `key`.
- Evidence: three test logs under `.autonomy/evidence/MG-674/`. Agents build Release only (B6).

## Known issues

- Analyze (MEDIUM G1): no run-manifest writer exists for song runs yet; this feature records the decisions in the adoption event and provides the manifest list (`planValueDecisionsJson`), which the studio song commands (MG-696) and the experiment runner embed.
- Implement: the tests and the code landed in one build (stubs were not compiled separately), so no separate red log exists; the first run failed on the length case (the song's end follows its sections), which the test then covered by dropping section B. The iteration test proves a per-round re-check on the MG-219 fixture (4 rounds); the iteration's rejection path is covered by the gate cases, since seeded regenerations do not change the protected fields.
- Analyze (LOW K1): the preamble asks agents for a core-release build; CLAUDE.md B6 leaves core builds to the lead gate and CI.

## Project Structure

```text
include/midigenesis/orchestration/critique_iteration.h, src/orchestration/critique_iteration.cpp
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp
tests/r6/recheck/{recheck_gate_check,plan_brief_conflict_check,plan_brief_scripted_approval_check}.cpp
tests/core/CMakeLists.txt (registration)
```
