# Tasks: MG-893 MG-732 parity follow-ups

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-originality.md
**Tests**: test-first (requested).

## Phase 1: Setup

- [X] T001 Confirm the 11 disagreement rows and the export probe baseline from docs/lab/reference/cli/parity-report.md and tests/cli/studio/parity/parity_check.cpp (research R4 verdicts recorded in research.md)

## Phase 3: User Story 1 - export --originality-screen (P1) MVP

**Independent test**: cli.r6_studio_export_originality, cli.r6_parity_golden

- [X] T002 [P] [US1] Write tests/cli/studio/export/r6_studio_export_originality.cmake: package with the option writes originality_screen.json (schema midigenesis.originality_screen/1, outcome not_screened) listed in the bundle manifest.json; twice byte-identical; without the option no originality_screen.json; `--format mid --originality-screen` exits 2 with studio.usage.originality_screen and writes nothing; `--dry-run` writes nothing; register it in tests/cli/CMakeLists.txt (TIMEOUT 600, offscreen env)
- [X] T003 [US1] Golden: in tests/cli/studio/parity/parity_check.cpp add GoldenCase "export" (CLI `--originality-screen` vs exporter::exportBundle with originalityScreen=true, compare every file's sha256) and keep the default-options probe expecting exactly manifest.json,originality_screen.json to differ
- [X] T004 [US1] Implement in src/cli/studio_album_export.cpp: read `originality_screen` (boolean), refuse with studio.usage.originality_screen for format != package, set BundleOptions.originalityScreen; catalog param `originality_screen` {"type":"boolean"} and an example
- [X] T005 [US1] Map the flag in src/cli/studio_core.cpp: "originality-screen" in kFlags, params["originality_screen"]=true in the shared mapping
- [X] T006 [US1] docs/lab/reference/cli/parity-map.json: command export -> seam (seam entry, cli/gui hops, golden true, reason removed); IA action:actionExportBundle and dialog:QFileDialog:Export production bundle into -> seam on export; tests/cli/studio/parity/scripts/export.jsonl passes "originality_screen": true

## Phase 4: User Story 3 - audit disagreement reasons (P1)

**Independent test**: governance.r6_cli_parity, governance.r6_cli_parity_planted

- [X] T007 [US3] Planted maps in parity_check.cpp modePlanted: `audit-missing` (erase audit_reason from action:actionUndo) and `audit-stale` (set audit_reason on an agreeing seam item) each fail the map check
- [X] T008 [US3] Map check in parity_check.cpp modeMap: defect kind `audit` for a disagreement row without a non-empty `audit_reason` and for an `audit_reason` on an agreeing item; report section gains a reason column
- [X] T009 [US3] Add `audit_reason` to the 10 kept rows in docs/lab/reference/cli/parity-map.json (research R4)
- [ ] T010 [US3] Correct dialog:TakeReviewDialog in tests/cli/studio/audit/coverage-map.json to none:playback and regenerate docs/lab/reference/cli/studio-action-audit.json and .md (studio_action_audit.cmake MODE=write)

## Phase 5: User Story 2 - single consent store (P2): moved to MG-896 (first named MG-893b)

Lead decision 2026-12-06 (cycle-time rule 7): US2 is split into MG-896 (first named MG-893b) (added in amendment followups1206b). Its two tasks move
there: the single consent store or single reader across src/cli/studio_provider.cpp and
include/midigenesis/qt/consent.h, and the test cli.r6_consent_single_store. No US2 task remains in MG-893.

## Phase 6: Polish

- [ ] T013 Regenerate docs/lab/reference/cli/parity-report.md (`r6_cli_parity_check map <root> --write`), command-catalog.md and cli.md
- [ ] T014 Build and run the MG-893 tests and the governance/docs suite through the build token; record results in this file

## Dependencies

T002/T003 before T004-T006; T007 before T008; T008 before T009; T013 after T006 and T009/T010. US1 and US3 share parity_check.cpp and parity-map.json, so they run in sequence. US2 is parked.

## Implementation strategy

MVP is US1; US3 follows; US2 waits on the lead.
