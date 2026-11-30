# Tasks: MG-144 Security threat model

**Input**: spec.md, plan.md, data-model.md, contracts/threat-check-cli.md, quickstart.md
**Tests**: required (constitution V test-first); negative tests are written before the checker.

## Phase 1: Setup

- [x] T001 Create `docs/security/` and record the red baseline (checker absent) in `.autonomy/evidence/MG-144/red.log`

## Phase 2: Tests first (all stories)

- [x] T002 [P] Write `tests/scripts/test_threat_check.py`: clean scratch repo passes; implemented mitigation citing a missing test fails naming entry and test; planned mitigation without a valid MG id (MG-137..MG-301) fails; missing required field fails; category outside S|T|R|I|D|E fails; likelihood/impact outside ["low","medium","high"] fails; fewer than 20 entries or a missing STRIDE category fails; stale `threat-model.md` fails with `STALE`; seeded shell call, unallowlisted process launch and raw socket each fail with `SURFACE <file>:<line>` (3 of 3); allowlist entry without justification fails; commented call ignored

## Phase 3: User Story 1 — Register tied to tests (P1)

- [x] T003 [US1] Write `docs/security/threat-register.json` (schema "midigenesis.threat-register", version 1, scale ["low","medium","high"]) with ≥ 20 threats spanning all 6 STRIDE categories and every FR-001 area; implemented mitigations cite real CTest names, planned ones cite MG-169/170/171/196/199 etc.
- [x] T004 [US1] Implement register validation and CTest-name resolution (explicit `add_test(NAME x` plus stems of `tests/{unit,qt,gui}/test_*.cpp`) in `scripts/threat_check.py`

## Phase 4: User Story 2 — No dangerous tool surface (P1)

- [x] T005 [US2] Implement the surface policy in `scripts/threat_check.py` over `src/{mgl,orchestration,mcp,qt,ai}` and `include/midigenesis/{mgl,orchestration,mcp,qt,ai}` (comments/strings stripped): shell calls (`system(`, `_popen(`, `popen(`, `ShellExecute*`, `WinExec`, `cmd.exe`, `powershell`), process launches (`QProcess`, `CreateProcess*`, `_spawn*`, `_exec*`) outside `surface_allowlist`, raw sockets (`socket(`, `WSAStartup`, `QTcpSocket`, `QUdpSocket`, `QSslSocket`, `winsock2.h`) outside the allowlisted guarded transport

## Phase 5: User Story 3 — Readable threat model (P2)

- [x] T006 [US3] Generate `docs/security/threat-model.md` (trust boundaries, per-threat table, open risks) with `--write`; default run fails `STALE` on mismatch

## Phase 6: Polish

- [x] T007 Register CTest `governance.threat_model` and `governance.threat_model_negative` in `tests/CMakeLists.txt` (every preset, including core)
- [x] T008 [P] Link the threat model from `docs/security.md`
- [x] T009 Run unit tests and checker green; record green log in `.autonomy/evidence/MG-144/`

## Dependencies

T001 → T002 → (T003, T004) → T005 → T006 → T007 → T009; T008 independent.

## Implementation strategy

MVP is US1 + US2 (both P1); US3 follows from the same register.

## Phase 7: Convergence

- [x] T010 Flag shell program names (cmd.exe, powershell, pwsh, /bin/sh, bash) in string literals of scanned files, including allowlisted launchers, with a seeded test in tests/scripts/test_threat_check.py per T005/FR-005 (partial)
