# Tasks: MG-3316 Key, tempo and metre findings staged as parse or realisation

## Phase 1: Setup

- [ ] T001 Add CTest rows backlog.mg3316.ac01_parse_stage, .ac02_realisation_stage, .ac03_coincidental_default (staged_findings_check <case>) in tests/core/CMakeLists.txt; reconfigure for the new globbed source

## Phase 2: Foundational

- [ ] T002 Declare FindingStage, StagedFinding, PropertyVerdict (label "honoured | coincidental default | unknown | mismatched | not estimable"; text()) and stagedFindings(brief, planHeader, song) in include/midigenesis/analysis/staged_findings.h

## Phase 3: US1 - Parse stage (P1)

- [ ] T003 [US1] Brief against plan header for key (tonic pitch class and scale), tempo (within 0.5 BPM) and metre (exact): one parse finding at `plan header`, in src/analysis/staged_findings.cpp
- [ ] T004 [US1] Check: brief D minor, plan F major, notes F major: one parse finding, no realisation finding; planted "realisation" reporter rejected, in tests/core_standalone/staged_findings_check.cpp

## Phase 4: US2 - Realisation stage (P1)

- [ ] T005 [US2] Run actualEventFindings with the plan header as the request; violated key/tempo/metre findings become realisation findings with MG-1054's location and evidence; ambiguous or not estimable gives "not estimable", in src/analysis/staged_findings.cpp
- [ ] T006 [US2] Check: plan D minor, notes F major: one realisation finding; tempo 120 vs 100 and metre 3/4 vs 4/4 staged the same; planted "none" and "parse" reporters rejected, in tests/core_standalone/staged_findings_check.cpp

## Phase 5: US3 - Coincidental default (P1)

- [ ] T007 [US3] Labels: findings -> mismatched; brief unstated and plan matches notes -> coincidental default; stated and all match -> honoured, in src/analysis/staged_findings.cpp
- [ ] T008 [US3] Check: no brief key, plan C major, notes C major: "coincidental default", never honoured; honoured case; both-stages-wrong case; MG-1054 output of the same song identical before and after, in tests/core_standalone/staged_findings_check.cpp

## Phase 6: Polish

- [ ] T009 Build mg_core_tests; run `^backlog\.mg3316\.|^core\.findings`

## Dependencies

T001-T002 first; T003 before T004; T005 before T006; T007 before T008; T009 last. One file each, so no [P].
