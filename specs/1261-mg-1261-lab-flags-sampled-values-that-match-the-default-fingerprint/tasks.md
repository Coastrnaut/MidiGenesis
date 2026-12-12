# Tasks: Lab flags sampled values that match the default fingerprint (MG-1261)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/no-effect-flag.md](contracts/no-effect-flag.md)

## Phase 1: Setup

- [ ] T001 Note that MG-1261, 1262, 1265 and 1272 all change the lab report; the committed cycles under docs/lab/cycles/ are regenerated once after all four (group task)

## Phase 2: Foundational

- [ ] T002 Add `int sample = 0;` and `std::string noEffectOf;` to `LabCandidate` and `std::size_t noEffect = 0;` to `LabReport` in include/midigenesis/generators/discovery_lab.h

## Phase 3: User Story 1 - no-effect samples flagged (P1)

**Independent test**: `catalog.lab_no_effect` replays c03 and finds -002 flagged against -000.

- [ ] T003 [US1] In `runLabCycle` (src/generators/discovery_lab.cpp) record the sample index; after the batch, for each valid candidate with sample > 0 find the valid sample-0 candidate with the same strategy, role and seed; equal fingerprints set `noEffectOf` and count `noEffect` (rule from data-model.md: "flagged iff status valid, sample > 0, a valid sample-0 candidate ... exists ... and fingerprints are equal")
- [ ] T004 [US1] JSON: `"flag": "no_effect"`, `"sameAs"` on flagged candidates and `counts.noEffect` in `labReportJson` (src/generators/discovery_lab.cpp)
- [ ] T005 [US1] Markdown: section "## Sampled values with no effect" after "Candidates that failed a check", one line per flagged candidate (id, strategy, params, seed, first 8 hex of the fingerprint, default id) or "None." in `labReportMarkdown`
- [ ] T006 [US1] `lab_tool no-effect ROOT` in tests/tools/lab_tool.cpp: replay c03, require -002 -> -000 and -003 -> -001, no sample-0 flag, no flag on a differing fingerprint; clear the flags in a copy and require the same check to refuse it; exit 0/1 with the named defect
- [ ] T007 [US1] Register CTest `catalog.lab_no_effect` in tests/catalog/CMakeLists.txt

## Phase 4: Polish

- [ ] T008 Regenerate docs/lab/cycles/*/report.json|md with `lab_tool run` (group step) and run `catalog.discovery_lab`, `catalog.discovery_lab_negative`, `catalog.lab_no_effect`; record results in specs/1261-.../evidence.md

## Dependencies

T002 -> T003 -> T004/T005 -> T006 -> T007 -> T008.

## Implementation strategy

Single story; MVP is the whole feature.
