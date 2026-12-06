# Tasks: Studio action audit: IA catalogue, legacy commands and experiment instruments (MG-694, R6-206)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit.md, quickstart.md
**Tests**: required (preamble S5, test-first): `governance.r6_studio_action_audit`, `docs.r6_studio_action_audit`.

## Phase 1: Setup

- [X] T001 Register `governance.r6_studio_action_audit` (MODE=check) and `docs.r6_studio_action_audit` (MODE=rows) in tests/cli/CMakeLists.txt with the driver tests/cli/studio/audit/studio_action_audit.cmake (EXE paths of midigenesis, midigenesis_ws, mg_repo_check; WORK in the build folder; TIMEOUT 120); re-run `cmake --preset windows-msvc-ninja`
- [X] T002 Driver tests/cli/studio/audit/studio_action_audit.cmake: capture `midigenesis --help`, `midigenesis_ws --help` (stdout plus stderr) and `midigenesis_ws studio --help --json` into WORK, then run `mg_repo_check studio-action-audit --root ROOT --inputs WORK` with `--rows` or `--write` by MODE; fail on a non-zero exit

## Phase 2: Foundational

- [X] T003 Check tools/repo_check/checks/studio_action_audit.cpp: input readers (IA items of kind action or dialog, studio command ids, help usage lines with `a|b` expansion, MCP tool names, backticked experiment spans inside `## Exx`), the coverage map reader (`mg.studio.action_audit.map/1`, reason keys, MCP prefixes `x.*`, planned_commands) and the in-memory generation (rows sorted, summary)

## Phase 3: User Story 1 and 2 - IA, legacy and MCP rows (P1)

- [X] T004 [US1] [US2] Self-test planted cases first in the same file: unmapped IA item, stale map entry, unknown studio command, unknown reason key, bad planned id, duplicate IA id; each must produce its defect
- [X] T005 [US1] [US2] Coverage map tests/cli/studio/audit/coverage-map.json covering all 133 IA actions and dialogs, every legacy command, every MCP tool (prefixes allowed) with reasons

## Phase 4: User Story 3 - experiment commands (P1)

- [X] T006 [US3] Planted cases: a `midigenesis mgl compile` span is a counted violation; a studio span with neither command nor planned entry is `no_instrument`; a violation removed from the Markdown is `hidden_violation`
- [X] T007 [US3] Experiment classification (longest catalog prefix, else planned_commands longest prefix, else defect; non-studio programs are violations) and the map's planned_commands (analyze R6-069, song R6-064, bench R6-151, mgl fuzz/roundtrip R6-174, mgl repair/validate R6-175, theory R6-218, lab R6-011)

## Phase 5: User Story 4 - regenerated, never hand-edited (P2)

- [X] T008 [US4] JSON (`mg.studio.action_audit/1`, `dump(2)`) and Markdown rendering; check mode compares with the committed files (first differing line, `stale`); `--write` writes both; planted stale Markdown case
- [X] T009 [US4] `--rows` docs mode on the committed JSON (row coverage against the inputs, summary counts, violations listed in the Markdown)
- [X] T010 Generate docs/lab/reference/cli/studio-action-audit.json and .md with the driver in MODE=write

## Phase 6: Polish

- [X] T011 Test-count check: `ctest -N -R "^(governance\.r6_studio_action_audit|docs\.r6_studio_action_audit)$"` reports Total Tests: 2
- [X] T012 Run the named tests, `governance.r6_repo_check_helpers` (self-tests) and `^(governance|docs)\.` in Release
- [X] T013 Evidence under .autonomy/evidence/MG-694/ (logs, summary line, revision)
- [X] T014 Merge main, rebuild, full Release ctest once for the group (lead's group rule); checklist count 0 and report

## Dependencies

T001-T002 -> T003 -> US1/US2 (T004 before T005) -> US3 (T006 before T007) -> US4 (T008-T010) -> Polish.
