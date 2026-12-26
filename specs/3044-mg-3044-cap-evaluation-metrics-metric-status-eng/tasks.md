# Tasks: MG-3044 Lead-line lookup states in the metrics batch

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/lead-states.md](contracts/lead-states.md)

**Tests**: requested (FR-005, SC-001..SC-003).

**CTest regex** (feature and touched areas):
`^(core\.metrics_batch_(units|lead_states)|cli\.metrics_batch|cli\.r6_studio_catalog_sufficiency|analysis\.range_profile_[a-z_]+|governance\.r6_test_honesty)$`

**Planted faults** (`core.metrics_batch_lead_states` must reject both):
- PF-1: song C's row status with "no_match" replaced by "invalid" (no match merged into invalid).
- PF-2: the summary counts with song B counted as mapped (missing 0, mapped 2; missing merged into mapped).

## Phase 1: Setup

- [x] T001 Read include/midigenesis/analysis/metrics_batch.h:30-75, src/analysis/metrics_batch.cpp:56-62,80-110,128-201, src/cli/studio/studio_metrics_batch.cpp:75-165, src/analysis/range_profile.cpp:357-372, tests/cli/studio/metrics_batch/metrics_batch_check.cpp:180-225 and metrics_batch_cli.cmake:60-110

## Phase 2: Foundational

- [x] T002 In include/midigenesis/analysis/metrics_batch.h add `std::string leadState;` to `BatchRow` (comment: "\"\" (no lead value) | mapped | no_match | invalid | not_looked_up", MG-3044) and declare `struct LeadLookup { std::string state; const Track* track = nullptr; };` and `LeadLookup leadLookup(const Composition& c, const std::string& value, std::string* why);`

## Phase 3: User Story 1 - Each song's lead lookup has one named state (P1)

**Goal**: four states, failed rows named, summary counts. **Independent Test**: `core.metrics_batch_lead_states` and `cli.metrics_batch`.

- [x] T003 [US1] In src/analysis/metrics_batch.cpp add `leadLookup`: a value `leadTrackIndex` accepts -> `melodyTrackByIndex` (mapped or invalid); a name no track has exactly -> no_match with why = the existing melodyTrackByName message; else `melodyTrackByName` -> mapped or invalid with its why. `melodyTrackByName`/`melodyTrackByIndex` keep their signatures and messages
- [x] T004 [US1] In `scoreBatchEntry` (lines 145-163): set `row.leadState = "not_looked_up"` on every io or parse failure (before the lookup, with or without a lead value); replace the lookup with `leadLookup`; set `row.leadState` to its state; on failure return `failedRow(row, "error: melody-track: " + state + ": " + why)`; `failedRow` keeps `leadState`; ok rows unchanged in every other field
- [x] T005 [US1] In src/cli/studio/studio_metrics_batch.cpp after `scoreBatch` (line ~106), when `p["lead_lane_from"].isString()`: count rows by `leadState` ("" = missing, which only ok rows can have) into `j["lead_states"] = {mapped, missing, no_match, invalid, not_looked_up}`; without a lead map add nothing; add `"lead_states": {"type": "object", "properties": {five non-negative integers}}` to the result schema at line 159 (optional, not in `required`)
- [x] T006 [P] [US1] In tests/cli/studio/metrics_batch/metrics_batch_check.cpp add case `lead_states`: five in-memory songs A-E of US1 (A: a pitched "Lead" track; B: no map line; C: mapped to "Vocal", absent; D: mapped to "Drums", its drum track; E: `#9` with 3 tracks) and an ambiguous-name song F -> leadState mapped, "", no_match, invalid, invalid, invalid; C's status starts "error: melody-track: no_match: " and D's, E's, F's "error: melody-track: invalid: "; A's and B's values and statuses equal those of the same songs scored today (no lead / --melody-track Lead)
- [x] T007 [US1] Add case `lead_states_planted`: a checker of row states and counts (recomputed from the songs and the map) passes on the real rows and counts and rejects PF-1 and PF-2; print "metrics_batch_check lead_states_planted: OK" only when both are rejected; register `core.metrics_batch_lead_states` in tests/core/CMakeLists.txt (pattern lines 1919-1923) running both cases, and add its reviewed entry to tests/r6/end_user_paths/honesty-reasons.json
- [x] T008 [US1] In tests/cli/studio/metrics_batch/metrics_batch_cli.cmake B4: with the existing map (line 71) the summary has `lead_states` mapped 2, no_match 1, not_looked_up 2 (missing.mid, broken.mid), missing 5, invalid 0, adding up to rows=10; the NO_SUCH_TRACK row's status starts "error: melody-track: no_match: "; a run without `--lead-lane-from` has no `lead_states`

## Phase 4: Polish

- [X] T009 Run the CTest regex above through the build and test tokens; all pass (SC-003: existing B1-B8 and units unchanged) (2026-12-25: every test of the regex but one Passed in gate 4c, run 20261225T034316Z; the one outside the gate tier, cli.r6_studio_catalog_sufficiency, Passed in windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T008; T006 after T004; T007 after T006; T009 last.

## Implementation Strategy

About 1.5 hours, no split, no GUI part. MVP = T002-T007.

## Gate 4c review (2026-12-25)

- T009: every test of the regex passed in gate 4c except cli.r6_studio_catalog_sufficiency, which is outside the gate tier; the CI full run has it (see T009).
