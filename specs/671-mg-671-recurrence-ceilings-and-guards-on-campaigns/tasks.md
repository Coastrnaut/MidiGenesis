# Tasks: Recurrence ceilings and guards on campaigns

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/campaign-guard.md
**Tests**: named tests are required and written first (red), then the implementation.

## Phase 1: Setup

- [X] T001 Add tests/r6_campaign_guards.cmake (core.r6_recurrence_ceiling, core.r6_campaign_guards; mg_core_tests standalone programs, PASS_REGULAR_EXPRESSION "...: OK") and include it from tests/CMakeLists.txt
- [X] T002 Declare the API in include/midigenesis/evolution/campaign_guards.h (kCampaignGuardsVersion "mg.campaign_guards.v1", window 4, list cap 64, code `evolve.guard.recurrence_over_ceiling`, exactRecurrence, parse/print theme, campaignGuardVerdict, CampaignGuard recorder with wrap() and toJson())

## Phase 2: Tests first (red)

- [X] T003 [P] [US1] tests/core_standalone/r6_recurrence_ceiling_check.cpp: exact recurrence on planted lines (all-repeat = 1, no repeat = 0, transposed repeat not counted, < 4 notes unknown); ceiling verdict over/at/unknown; theme parse ("recurrenceCeiling" 0..1; -0.1, 1.5, "x" refused with campaign.bad_theme); campaign config hash unchanged without new fields and round trip with them (FR-001, FR-002, FR-008)
- [X] T004 [P] [US1] tests/core_standalone/r6_campaign_guards_check.cpp: plain and staged seeded campaigns with a ceiling between the min and max exact recurrence of the seed population; guarded: selected <= ceiling, >= 1 flagged rejected; guard off: state off, 0 rejected, flagged recorded; ceiling 0 with guard on: plain job fails campaign.job_failed "no candidate passed the guards", staged job failed guard_rejected (FR-003..006, SC-001, SC-003)
- [X] T005 [P] [US2] tests/cli/r6_campaign_guard_flag.cmake + tests/fixtures/r6_campaign_guard.json, registered as cli.r6_campaign_guard_flag in tests/cli/CMakeLists.txt: no flag vs --guard on identical best sha and guard block; --guard off state off; --guard maybe -> exit 2; --resume with --guard -> exit 2 (FR-007, SC-002)
- [X] T006 Build Release and record the red state of the three tests (red: the tests did not compile until the API was implemented; first real runs then failed on the measure, see T007 note)

## Phase 3: User Story 1 - guarded campaigns (P1)

- [X] T007 [US1] src/evolution/campaign_guards.cpp: implement the header (melodyNotes line, keyed windows, checkSongGuards on computeMetrics values, CampaignGuard wraps a composite-score function returning -1 when flagged and guard on, recording each flagged evaluation)
- [X] T008 [US1] include/midigenesis/evolution/campaign.h + src/evolution/campaign.cpp: guard/theme fields (printed only when set), job theme override, JobResult guard/flagged (checkpoint defaults), wrapped score, guard block in result.json, explicit best re-check -> campaign.job_failed
- [X] T009 [US1] include/midigenesis/evolution/staged_campaign.h + src/evolution/staged_campaign.cpp: guard/theme fields, wrapped score for evolve and refine with guard records in evolve.json/refine.json, finalize re-check -> failed guard_rejected with guard block in result.json

## Phase 4: User Story 2 - CLI flag (P1)

- [X] T010 [US2] src/cli/main.cpp: `guard` value option on campaign; on|off validation (exit 2), refused with --resume (exit 2), sets cfg.guard; summary ` guard=`, job lines ` flagged=`; usage text
- [X] T011 [US2] Pin the fixture ceiling in tests/fixtures/r6_campaign_guard.json from an observed run so both flagged and passing candidates exist

## Phase 5: Polish

- [X] T012 [P] Docs: docs/cli/README.md (flag), docs/lab/reference/guides/campaigns.md (theme, guard, guard block); tests/scripts/cli_option_check.py only if it lists campaign options exhaustively
- [X] T013 Build Release; named regex count 3 and pass; existing campaign tests (`campaign`) pass; evidence under .autonomy/evidence/MG-671/
- [X] T014 Checklists 0 unchecked

## Dependencies

T001-T002 -> T003-T005 -> T006 -> T007 -> T008, T009 -> T010 -> T011 -> T012-T014.
