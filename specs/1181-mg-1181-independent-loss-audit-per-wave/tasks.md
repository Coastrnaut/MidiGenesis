# Tasks: Independent loss audit per wave (MG-1181)

**Input**: `specs/1181-mg-1181-independent-loss-audit-per-wave/` (spec, plan, research, data model, contracts/cli.md,
quickstart)
**Start condition**: PARKED until rc.2 and the owner's unpark; MG-1180 recorded pass; must land before the first signed
retirement wave. Tests are requested by the spec (FR-006, SC-003).

## Phase 1: Setup

- [ ] T001 Create the empty folder `tests/fixtures/wave_audits/` (no README) and `tests/fixtures/wave_audits/planted/`
- [ ] T002 Add the `writers` line format (`writers<TAB>session, session, ...`) to the wave list reader used by MG-1125 and MG-1183, without changing their existing columns, in `tools/repo_check/checks/wave_audit.cpp` (reader local to this check)

## Phase 2: Foundational

- [ ] T003 Implement the audit file reader (header row; fields source, obligation, kind, mapping, note; kinds exactly "`requirement`, `success-criterion`, `limitation`, `qualification`, `negative-result`"; signature keys `auditor`, `time_est`, `wave_sha256`, `statement`) in `tools/repo_check/checks/wave_audit.cpp`
- [ ] T004 Register the `wave-audit` subcommand with exit codes 0/1/2 and the output lines of contracts/cli.md in `tools/repo_check/CMakeLists.txt` and the checker's command table

## Phase 3: User Story 1 - Every obligation in a wave is accounted for (P1)

**Independent test**: a planted wave with three obligations fails with two mapped and passes with three.

- [ ] T005 [US1] Collect obligations of each retired spec folder: every line of spec.md starting `- **FR-` or `- **SC-` (plain string comparison, no regular expressions), reading `--resolved DIR/<mg-id>.spec.md` for folders already retired, in `tools/repo_check/checks/wave_audit.cpp`
- [ ] T006 [US1] Check mappings: successor is an MG id in the ledger or `specs/<folder>/spec.md:FR-NNN` in a folder that is not retired, `manual:<id>` accepted by form; `superseded:<id>` needs an existing id; `withdrawn` needs owner words, time (EST) and session and is refused for `negative-result` (`AUDIT_UNMAPPED`, `AUDIT_SUCCESSOR_MISSING`, `AUDIT_BAD_DISPOSITION`) in `tools/repo_check/checks/wave_audit.cpp`
- [ ] T007 [P] [US1] Plant the trees `unmapped`, `successor-missing` and `withdrawn-negative` under `tests/fixtures/wave_audits/planted/`

## Phase 4: User Story 2 - The auditor is not a writer of the wave (P1)

**Independent test**: an audit signed by a writer fails.

- [ ] T008 [US2] Collect writers (wave `writers` line, MG-1125 `approvals.tsv` owner and approver columns, MG-1180 catalog approvals) and compare with `auditor` as exact strings after trimming spaces (`AUDIT_AUDITOR_IS_WRITER`) in `tools/repo_check/checks/wave_audit.cpp`
- [ ] T009 [US2] Check the signature block is complete, `statement` is exactly `0 unmapped obligations`, and `wave_sha256` equals the SHA-256 of the wave list bytes (`AUDIT_SIGNATURE`, `AUDIT_WAVE_CHANGED`) in `tools/repo_check/checks/wave_audit.cpp`
- [ ] T010 [P] [US2] Plant the trees `auditor-is-writer`, `no-signature` and `wave-changed` under `tests/fixtures/wave_audits/planted/`

## Phase 5: User Story 3 - No wave lands without its audit (P2)

**Independent test**: two wave lists with one audit fail naming the other wave; no wave lists pass with "0 waves".

- [ ] T011 [US3] Pair every wave list (MG-1125 `tests/fixtures/r8_waves/wave-NN.tsv`, MG-1086 spec retirement wave lists, the wave 6 release check) with `tests/fixtures/wave_audits/<wave-id>.tsv` (`AUDIT_MISSING`) in `tools/repo_check/checks/wave_audit.cpp`
- [ ] T012 [P] [US3] Plant the tree `audit-missing` and a passing tree `all-mapped` under `tests/fixtures/wave_audits/planted/`

## Phase 6: Polish

- [ ] T013 Write the driver (real tree; each planted tree with its expected code; MG-1180 `spec-archive resolve` copies into a build-tree folder for `--resolved`) in `tests/repo_check/wave_audit.cmake` and register `governance.wave_loss_audit` and `governance.wave_loss_audit_negative` in `tests/repo_check/CMakeLists.txt`
- [ ] T014 Time 25 planted waves of 50 paths each (under 30 s, FR-008) and record the number in the feature's evidence notes
- [ ] T015 Show with `git diff --name-status` that no audited file, wave list or spec folder changed (FR-010)

## Dependencies

Setup, then Foundational, then US1, US2 and US3 (independent after T004), then Polish. T013 needs MG-1180's resolver.

## Parallel examples

- T007, T010 and T012 (planted trees in separate folders).

## Implementation strategy

MVP is US1 (no unmapped obligation); US2 adds independence and signature integrity; US3 completeness across waves. One
group branch, one gate.
