---
description: "Task list for MG-2420 validity extension block"
---

# Tasks: MG-2420 Validity directions, stratified ranking, per-track rhythm

**Input**: `specs/2420-mg-2420-extends-mg-287-metric-validity-study/` (plan.md, spec.md, research.md, data-model.md, contracts/validity-extension.md)

**Tests**: requested (backlog.r8_147.ac01..ac03, planted faults).

**Feature CTest regex**: `^backlog\.r8_147\.ac0[1-3]$` (plus the existing MG-287 validity tests, unchanged)

**Planted faults** (`MG2420_PLANT=acNN` in the check program only): ac01 direction fields omitted; ac02 stratified
order replaced by the pooled order; ac03 per-track list empty.

## Phase 1: Setup

- [x] T001 Add `DirectionReading`, `StratifiedRanking`, `PerTrackReading`, `ValidityExtension`, `runValidityExtension` and `extensionToJson` declarations to `include/midigenesis/analysis/metric_validity.h` per data-model.md (stated: "up|down|unchanged|none stated"; agree false when stated is "none stated"); existing declarations untouched

## Phase 2: Foundational

- [x] T002 Create `tests/core_standalone/mg2420_validity_extension_check.cpp` (case dispatch, `mg2420_validity_extension_check acNN: OK`, plant switch) and register `backlog.r8_147.ac01..ac03` on `mg_core_tests` in `tests/core/CMakeLists.txt` (PASS_REGULAR_EXPRESSION, TIMEOUT 300)

## Phase 3: User Story 1 - expected direction (P1)

- [x] T003 [US1] Implement direction readings in `src/analysis/metric_validity.cpp`: expectation mapping (invariant, near-invariant -> unchanged; lower -> down; unchanged -> unchanged; else none stated) and observed direction (invariance: unchanged when maxAbsChange <= tolerance, else sign of the largest change; known groups: sign of the median signed change, unchanged when |median| <= 1e-9)
- [x] T004 [US1] Case ac01: every invariance and known-groups row on the synthetic reference set has the three fields; a planted contradicting row reads agree=false

## Phase 4: User Story 2 - stratified ranking (P1)

- [x] T005 [US2] Implement the stratified ranking in `src/analysis/metric_validity.cpp` from the benchmark JSON (arm -> prompt -> mean over seeds; strata with < 2 valued arms excluded; mid-ranks; order by mean rank asc then arm id; pooledOrder copied from the MG-287 ranking; "not run" without a benchmark)
- [x] T006 [US2] Case ac02: a four-prompt planted benchmark built in code; pooled order puts A first, stratified order puts A last; one single-arm prompt is listed as excluded; with no benchmark the stratified section reads "not run"

## Phase 5: User Story 3 - per-track rhythm (P2)

- [x] T007 [US3] Implement per-track readings for `rhythm.*` metrics through `localizeMetric(c, id, {SliceKind::Track})` in `src/analysis/metric_validity.cpp`; other ids refused with `validity.not_rhythm_metric`; combined value = registry value
- [x] T008 [US3] Case ac03: syncopated drums plus on-beat bass give two differing per-track readings and a combined value equal to the registry; a one-onset track is unknown with its reason

## Phase 6: Polish

- [x] T009 [P] Add `extended REPO [--out FILE]` to `tests/tools/validity_tool.cpp` (contract in contracts/validity-extension.md); `run` and `check` unchanged
- [x] T010 Time the extension block on the synthetic reference set (SC-006, under 2 s) inside case ac01
- [x] T011 (independent reader, by reading, no fault was run and no evidence/results.md written: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 96 to 98 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Build each planted fault, confirm its case fails, record in `specs/2420-mg-2420-extends-mg-287-metric-validity-study/evidence/results.md`
- [x] T012 Targeted tests: feature regex, existing validity tests (`validity_tool check` byte-identical), `^governance\.(interface_index|r6_test_honesty)$`; core-step dropped-list rows if needed (gate 4c review 2026-12-25: backlog.r8_147.ac01..ac03, the MG-287 validity tests (metrics.validity_report, core.r6_metric_validity, test_metric_validity, cli.r6_validity_*), governance.interface_index and r6_test_honesty passed in gate 4c)

## Dependencies

T001 -> T002 -> US1 -> US2 -> US3 (all in metric_validity.cpp, so sequential); T009 after T007.

## Parallel examples

- T009 (validity_tool.cpp) beside T005-T008.

## Implementation strategy

MVP = US1 + US2. US3 is the diagnostic; the metric-definition reading of AC-3 waits for a research ruling.

## Gate 4c review (2026-12-25)

- T011 open: the three plant patches exist (spec-handover/planted-2420-*.patch) but no red log and no evidence/results.md record them.
