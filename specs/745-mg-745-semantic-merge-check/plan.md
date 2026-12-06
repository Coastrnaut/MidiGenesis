# Implementation Plan: Semantic merge check

**Branch**: `feat/mg-745-876-theory-followons` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Add semantic findings to the merge conflict report: run the MG-742 located voice-leading checker's metric reading
(`theory::checkVoiceLeadingMetric`, which reuses metric_voice.cpp) and the existing per-track melody-chord fit on the
merged candidate and on the target version, and report what the merge adds (register collisions, parallel fifths and
octaves, chord-fit drops of more than 0.10). `commitMerge` refuses a flagged merge with `ws.merge.semantic` unless the
caller passes `acceptSemantic`; the accepted merge records `accept_semantic=<n>` and the finding keys in the revision
record's scope. `runMergeAction` and `studio branch merge --accept-semantic` carry the approval and the report.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets).
**Primary Dependencies**: mg_core: workspace (selective merge, conflict contract, merge action, document bridge),
theory (checkers.h metric reading), analysis (melodyChordFitByTrack). No Qt, no network.
**Storage**: the workspace store (unchanged schema); the acceptance note goes into the existing revision `scope` text.
**Testing**: `core.r6_semantic_merge` and `core.r6_semantic_merge_scripted_approval` (mg_core standalone programs on a
temporary workspace store).
**Target Platform**: Windows x64 native. **Project Type**: desktop app + CLI; this feature is core workspace + CLI flag.
**Performance Goals**: one extra metric reading of two versions per staged merge (the checker is linear in onsets
times parts; songs of a few hundred bars stay well under a second).
**Constraints**: Qt-free core, deterministic, offline; no new exit code; locks and stale refusals unchanged.
**Scale/Scope**: four finding kinds; merges of songs of any size.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake only | pass |
| II Offline deterministic core | Pure computation in mg_core; deterministic sort; no I/O beyond the existing store | pass |
| III Modular engines | Reuses the MG-742 checker and the existing chord-fit function; no third voice-leading implementation | pass |
| IV MIDI correctness | No import/export change | n/a |
| V Test-first, evidence | Two named tests first; evidence under .autonomy/evidence/MG-745/ | pass |
| VI Honest quality | Findings are advisory observations; approval is explicit and recorded; nothing is auto-fixed | pass |
| VII Provenance, privacy | No credentials or paths in reports | pass |

Post-design re-check: unchanged, all pass.

## Design

### API (contracts/semantic-merge.md)

`include/midigenesis/workspace/merge_conflicts.h` gains:

- `struct SemanticFinding { std::string kind, rule, key; Tick tick; int bar; double beat; std::vector<StableId> tracks;
  std::vector<std::string> trackNames; Json evidence; }`
- `inline constexpr double kChordFitDropThreshold = 0.10;`
- `std::vector<SemanticFinding> semanticFindings(const StagedMerge& staged)` (implemented in merge_conflicts.cpp)
- `Json semanticFindingJson(const SemanticFinding&)`

`include/midigenesis/workspace/selective_merge.h`: `struct MergeCommitOptions { bool acceptSemantic = false; };` and
`commitMerge(DocumentBridge&, const StagedMerge&, std::string label, const MergeCommitOptions& = {})`: after the
conflicts check, `semanticFindings(staged)` non-empty and not accepted -> `ws.merge.semantic` (message names the count
and the first keys); accepted -> `DocumentBridge::merge(..., scope)` with scope `merge; accept_semantic=<n>: <keys>`
(bounded to 2000 bytes). DocumentBridge::merge gains an optional `scope` argument (default "merge", unchanged).

### Detection

- Voice: `theory::checkVoiceLeadingMetric(score)` for the target (`staged.current.score`) and the candidate
  (`staged.proposed.score`); rules `metric.voice.crossing` -> `register_collision`, `metric.voice.parallel_fifths` ->
  `parallel_fifths`, `metric.voice.parallel_octaves_unisons` -> `parallel_octaves`. Each finding's track indexes map to
  stable track ids of its composition; key `semantic:<kind>:<tick>:<sorted ids joined by +>`. Reported = candidate keys
  not among target keys. Bar/beat from the finding (located by the checker). Evidence = the checker's witness.
- Chord fit: `analysis::melodyChordFitByTrack(score, harmonicSettingsFrom(score))` on both; per track name present in
  both with notes > 0 in both: drop = target share - candidate share > 0.10 -> `chord_fit_drop` at tick 0 (bar 1,
  beat 1), tracks = the candidate track id with that name, evidence {before, after, threshold}.
- Sort by tick, kind, key.

### Action and CLI

- `MergeActionRequest.acceptSemantic`; `mergeActionReport` adds `semantic` (array of finding JSON) and
  `accept_semantic`; runMergeAction passes the option to commitMerge.
- `studio branch merge`: `--accept-semantic` flag (kFlags + params `accept_semantic`), schema property
  `accept_semantic` (boolean), output schema `semantic`, `accept_semantic`; summary text mentions the hold.
- `ws.merge.semantic` -> exit 7 (refused) in studio_core.cpp (and the midigenesis_ws mapping shares that table).

### Files

| File | Change |
|---|---|
| include/midigenesis/workspace/merge_conflicts.h, src/workspace/merge_conflicts.cpp | SemanticFinding, semanticFindings |
| include/midigenesis/workspace/selective_merge.h, src/workspace/selective_merge.cpp | MergeCommitOptions, hold/accept in commitMerge |
| include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp | optional scope on merge |
| include/midigenesis/workspace/merge_action.h, src/workspace/merge_action.cpp | acceptSemantic, report fields |
| src/cli/studio_branch.cpp, src/cli/studio_core.cpp | flag, schema, exit mapping |
| tests/r6/semantic_merge/semantic_merge_check.cpp, semantic_merge_approval_check.cpp, tests/core/CMakeLists.txt | tests |
| docs/lab/reference/cli/command-catalog.md, studio-action-audit.* | regenerated |

## Test approach

- `core.r6_semantic_merge`: pure `mergeEnvelopes` fixtures (base, current, incoming envelopes built in code): bass over
  lead (register_collision), new harmony part in parallel fifths with the melody, octave plant, chords replaced under
  an unchanged lead (chord_fit_drop 1.0 -> 0.25), clean merge (0), pre-existing fifths in the target (0); determinism.
- `core.r6_semantic_merge_scripted_approval`: a temporary workspace store with main and an alternative branch: stage,
  commit without approval -> `ws.merge.semantic`, head and version count unchanged; scripted approver commits with
  acceptSemantic -> stored, record scope contains `accept_semantic=` and the keys; clean merge stores without note;
  runMergeAction with and without the flag gives the same results and the report fields.

## Evidence

`.autonomy/evidence/MG-745/`: ctest log of the two named tests with command, exit code, log sha256 and revision.

## Assumptions

- A1: chord-fit drop threshold 0.10 (reversible default).
- A2: findings compare the candidate with the target only; the incoming version is not checked on its own.
- A3: the acceptance note lives in the revision `scope` text (no store schema change); the merge decision rationale
  stays the label.
- A4: `midigenesis_ws merge` and MCP `song.merge` get no approval parameter here; they hold flagged merges.
- A5: lead decision L2 (reversible): the hold applies at every commitMerge caller; existing tests that merge clashing
  material on purpose pass `acceptSemantic` explicitly.

## Known issues

- Analyze pass 1 (2026-12-06): 0 CRITICAL, 0 HIGH; MEDIUM: the studio CLI exit 7 / `--accept-semantic` path (US2
  scenario 4) has no named automated test; T010 runs the quickstart commands and logs exit codes in the evidence, and the
  action path is covered by T007. LOW: FR-009 relies on the existing Qt-free guards (configure link check,
  `governance.qt_free_core`).
- Parallels come from the sonority-rank reading of the metric checker, which pairs pitch ranks, not declared parts:
  a crossing pair can be reported as both a collision and a parallel (both are listed).

## Project Structure

```text
specs/745-mg-745-semantic-merge-check/ plan.md research.md data-model.md quickstart.md contracts/semantic-merge.md tasks.md
src/workspace/merge_conflicts.cpp selective_merge.cpp merge_action.cpp document_bridge.cpp
tests/r6/semantic_merge/
```

## Complexity Tracking

No constitution violation.
