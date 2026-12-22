# Tasks: The workspace command line works end to end offline (MG-2974)

**Input**: specs/2974-mg-2974-additions-mg-332-eng/ (spec, plan, data-model, contracts/chain.md)
**Tests**: the test is the deliverable: `cli.ws.mg2974_offline_chain`.

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2974-mg-2974-additions-mg-332-eng/

## Phase 2: Foundational

- [X] T002 Create tests/cli/ws_mg2974_offline_chain.cmake whose first line is `cmake_minimum_required(VERSION 3.25)`, with a helper that runs `${WS}` with arguments, captures stdout, stderr and exit code, and fails naming the step, its exit code and the first 400 characters of output; and a helper that reads the main head from `info --json`

## Phase 3: User Story 1 - the offline chain (P1)

- [X] T003 [US1] Steps 1-4 in tests/cli/ws_mg2974_offline_chain.cmake: create (ok, workspace), info (ok, id, title, branches), compose `--form intro:2,verse:4 --seed 2974 --rounds 0 --json` (ok true, provider_calls 0, main_unchanged true, proposal.branch, proposal.hash), history of main and of the proposal branch (ok, revisions); main head unchanged after each
- [X] T004 [US1] Steps 5-7: merge preview (ok, schema mg.ws.merge/1, target.token; head unchanged), merge `--base TOKEN --apply` (ok; head changed), promote preview of the proposal head with proposal.hash (ok; head unchanged)
- [X] T005 [US1] Steps 8-11: export main twice as .mid (ok, bytes, export_report; files byte-identical by SHA256), validate (ok, problems), command with a workspace.info request file (a JSON object); print `mg2974 offline chain: OK 11 steps, 2 refusals`
- [X] T006 [US1] Register `cli.ws.mg2974_offline_chain` (guarded by `TARGET midigenesis_ws`, `-DWS=$<TARGET_FILE:midigenesis_ws> -DWORK=<binary dir>/mg2974_chain`, TIMEOUT 600, Qt PATH environment) in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - refusals (P2)

- [X] T007 [US2] Planted misuses in tests/cli/ws_mg2974_offline_chain.cmake: `create DIR2 --title T --no-such-option` exits 2 and DIR2 is absent or empty; merge `--apply` with the token from before the first apply exits 7 and the main head is unchanged

## Phase 5: Polish

- [X] T008 Re-run configure, build midigenesis_ws through the token, run `ctest -R "^cli[.]ws[.]mg2974_offline_chain$"`; `mg_repo_check cmake-script-policy` prints OK; fix any product defect the chain finds as a named change; remove RESUME.md (done: cli.ws.mg2974_offline_chain passes, "OK 11 steps, 2 refusals (stale: ws.service.stale), 43 semantic findings approved"; named fix: src/cli_ws/ws_cli.cpp merge takes --accept-semantic (MG-745), the interface index check reports 0 defects unchanged)

## Dependencies

T002 before T003-T007 (one file, sequential); T006 any time after T002; T008 last.

## Implementation strategy

One script grown step by step; refusals last.

## Phase 6: Convergence

- [X] T009 Print the contract's last line exactly (`mg2974 offline chain: OK 11 steps, 2 refusals`) with the stale code and the approved semantic count on a line before it, in tests/cli/ws_mg2974_offline_chain.cmake, per contracts/chain.md (partial)
