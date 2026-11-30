# Tasks: MG-297 Offline release regression

**Input**: design documents in `specs/297-mg-297-offline-release-regression/`
**Tests**: required (constitution V, test-first). Red-phase log: `.autonomy/evidence/MG-297/red-phase.log`.

## Phase 1: Setup

- [X] T001 Create the evidence directory `.autonomy/evidence/MG-297/` and record the starting revision in the red-phase log

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/scripts/test_offline_probe.py`: classifier fixtures (127.0.0.1, ::1, ::ffff:127.0.0.1 → loopback; 93.184.216.34, 2001:db8::1 → external; LISTEN on 0.0.0.0 → listener-external; UDP on 0.0.0.0 → udp-external); end-to-end seeded child connecting to a loopback listener is detected with `--deny-loopback`; proxy sink counts a seeded attempt; quiet child yields 0 endpoints with samples > 0; environment scrub removes key/proxy names and never echoes values (FR-006, FR-007, SC-003)
- [X] T003 [P] Write `tests/scripts/test_evidence_map.py` with synthetic repositories in a temp dir: complete ledger → OK; passed feature without evidence → `passed-without-evidence`; missing log → `missing-path`; altered log → `hash-mismatch`; pending unmapped → OK in default, FAILED with `--release`; shared batch log maps to both IDs; absent ID → `not-in-ledger`; exactly 165 entries (FR-009, SC-004)
- [X] T004 Register CTests `governance.offline_probe_selftest`, `governance.offline_probe_negative`, `governance.evidence_map_negative`, `governance.evidence_map`, and (Qt builds) `release.offline_smoke` in `tests/CMakeLists.txt` (FR-010)
- [X] T005 Build and run the new tests before implementation; save the failing output to `.autonomy/evidence/MG-297/red-phase.log`

## Phase 3: User Story 2 - Offline proof (P1)

**Independent test**: `python -I scripts/offline_probe.py selftest` and `ctest -R offline_probe`.

- [X] T006 [US2] Implement endpoint tables via ctypes (`GetExtendedTcpTable` AF_INET/AF_INET6 class 5, `GetExtendedUdpTable` class 1), descendant PID discovery (Toolhelp32) and classification in `scripts/offline_probe.py` (FR-006, FR-008)
- [X] T007 [US2] Implement the watcher (5 ms sampling thread, expected exit, timeout, exit 2 when tables are unreadable) and `watch` subcommand in `scripts/offline_probe.py`
- [X] T008 [US2] Implement the counting proxy sink and environment scrub (names only recorded) in `scripts/offline_probe.py` (FR-007)
- [X] T009 [US2] Implement `smoke`: CLI `--version`, `catalog`, generate → validate → export in a temp dir; MCP session through `tests/scripts/mcp_end_to_end.py` (origin build-tree); studio `--smoke-test` offscreen with plugin origin recorded; report `offline-smoke.json` with verdict `offline` only when "every command matched its expected exit, 0 violations, 0 proxy attempts, samples > 0" (FR-005)
- [X] T010 [US2] Implement `selftest` (seeded loopback detection, proxy count, quiet control) in `scripts/offline_probe.py` (SC-003)

## Phase 4: User Story 3 - Evidence map (P2)

**Independent test**: `ctest -R evidence_map`.

- [X] T011 [US3] Implement `scripts/evidence_map.py check` (read-only ledger; per ID evidence, hash verify, spec dir, problems; JSON + Markdown output; default vs `--release`) (FR-009)

## Phase 5: User Story 1 - Orchestrated regression (P1)

**Independent test**: one full run produces 11 logs, `manifest.json` and verdict.

- [X] T012 [US1] Implement `scripts/release_regression.ps1`: 11 ordered steps with raw logs via cmd redirection, SHA-256, durations, source revision, dirty flag, tool versions, note "debug tests skipped by owner decision (Debug is built)", skipped-after-failure, verdict, exit code (FR-001..FR-004)
- [X] T013 [US1] Package steps: `cpack ... -B <tmp>/cpack`, `check_package.py --zip` with manifest, extract to `<tmp>/pkg`, remove temp dir unless `-KeepPackage` (FR-001)

## Phase 6: Polish

- [X] T014 [P] Document usage, outputs and limits in `docs/release/offline-regression.md`; add an implementation note to `docs/research/round2-musical-intelligence.md`
- [X] T015 Build Debug+Release, run `ctest --preset windows-msvc-release -R "offline_probe|evidence_map|offline_smoke"`, core build + `ctest --preset windows-msvc-core-debug -R "offline_probe|evidence_map"`; save logs to `.autonomy/evidence/MG-297/`
- [X] T016 Run the full regression once; keep its raw logs under `.autonomy/evidence/MG-297/<run-id>/` (FR-011)
- [X] T017 Repository hygiene: no user-profile paths in tracked files, /W4 /WX unaffected, scoped commits

## Dependencies

T001 → T002/T003 (parallel) → T004 → T005 → US2 (T006..T010) and US3 (T011) in parallel → US1 (T012, T013 need both) → T014..T017.

## Implementation strategy

MVP: US2 + US3 (fast, default-CTest tooling); then US1 orchestrator and the one full run.

## Phase 7: Convergence

- [X] T018 Document in docs/release/offline-regression.md that very short commands may get a single sample and that per-command sample counts are in offline-smoke.json, per US2/AC1 (partial)
