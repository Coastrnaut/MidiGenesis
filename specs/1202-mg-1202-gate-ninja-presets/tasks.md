# Tasks: Gate on Ninja + sccache presets (MG-1202)

**Input**: specs/1202-mg-1202-gate-ninja-presets/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: requested by the spec (FR-012): planted CTests, no product build.

## Phase 1: Setup

- [X] T001 Confirm the precondition manifest (G-R8-10, 280442f82, six steps exit 0, clean) and cite it in docs/lab/engineering/process/regression-and-ci.md (done together with T014)

## Phase 2: Foundational

- [X] T002 Add a `_gate_ctest_results` style parser (final result per test name from `Test #N: <name> ... <result>` lines, last line wins) to cmake/gate_family_parity.cmake skeleton with option handling (`PARITY_VS`, `PARITY_NINJA`, `PARITY_REPO`, `PARITY_OUT`; any other `PARITY_*` refused naming it)

## Phase 3: User Story 1 - Ninja batch gate records its family (P1)

**Goal**: manifest names a non-default family; resume refuses a family change; pins-digest.txt at the end of a passing run.
**Independent test**: governance.gate_preset_family_manifest on a planted repository with pass-probe steps.

- [X] T003 [US1] cmake/gate.cmake `_gate_write_manifest`: write `"preset_family": "<family>"` right after `"kind"` only when `_GATE_FAMILY` differs from `MG_HOST_PRESET_FAMILY` ("Absent = host default")
- [X] T004 [US1] cmake/gate.cmake resume: read the recorded `preset_family` (absent = host default) and refuse before any step with "recorded with preset family '<a>', resumed with '<b>'"
- [X] T005 [US1] cmake/gate.cmake `_gate_finish`: write `pins-digest.txt` ("Lines `<sha256 lowercase>  <repo-relative path>` (two spaces), sorted by path ... `MISSING` instead of the hash for an absent file. LF line ends, trailing newline") when `${GATE_EXEC_REPO}/tests/fixtures/pins-manifest.json` exists; mirror into the main run dir in worktree mode
- [X] T006 [US1] Header comment of cmake/gate.cmake: document the family key, resume refusal, pins digest and the invocation rule (steps come from the invoking checkout)
- [X] T007 [P] [US1] tests/governance/gate_preset_family_manifest_test.cmake: planted repo; default run has no key and no change in key order; `-DGATE_PRESET_FAMILY=mgfix` run has the key after kind; resume with another family refused; pins-digest written (sorted, MISSING line) when a planted pins manifest exists, absent otherwise; commands action shows install/cpack on windows-msvc under windows-msvc-ninja
- [X] T008 [US1] Register governance.gate_preset_family_manifest in tests/governance/CMakeLists.txt and add its row to tests/governance/dispositions.json

## Phase 4: User Story 2 - VS vs Ninja parity (P1)

**Goal**: one command proves identical per-test results and pinned files between a VS and a Ninja gate of one revision.
**Independent test**: governance.gate_family_parity on planted run folders.

- [X] T009 [US2] cmake/gate_family_parity.cmake refusals: unreadable manifest, different `source_revision`, `worktree_dirty` true, any step exit != 0, VS side family not absent/`windows-msvc`, Ninja side family not `windows-msvc-ninja` ("family-parity: REFUSED <reason>", exit 1)
- [X] T010 [US2] cmake/gate_family_parity.cmake per-test parity: same set of test steps; per step same names and same final results; differences `<step>: <test>: vs=<r> ninja=<r>`; known-flaky lists per side (information)
- [X] T011 [US2] cmake/gate_family_parity.cmake pins: committed digest from `git archive <rev> -- tests/fixtures/pins-manifest.json` then the listed files, extracted with `cmake -E tar` in a temporary folder (removed); compare each side's pins-digest.txt (or committed, labelled) with the other and with committed
- [X] T012 [US2] cmake/gate_family_parity.cmake required tests: every `property_check.test` of the committed pins manifest and every test named `*golden*` present and Passed in both; report family-parity.txt (default `<PARITY_NINJA>/family-parity.txt`), exit 0 only on PASS
- [X] T013 [P] [US2] tests/governance/gate_family_parity_test.cmake: planted git repo with a pins manifest (two files, one property-check test) and planted VS/Ninja run folders; identical pair passes; negatives: per-test result, missing test, pins digest line, missing property-check test, revision mismatch, failed step, wrong family, unknown PARITY option; old VS folder without digest passes with "committed" label. Register governance.gate_family_parity + dispositions row

## Phase 5: Recorded-gate check (FR-013, serves US1)

- [X] T014 [US1] tools/repo_check/checks/gate_evidence.cpp: read `preset_family`; absent → unchanged; `windows-msvc-ninja` → required commands and ctest -N preset matching use the Ninja names mapped to the VS list names, and each required step must use `--preset windows-msvc-ninja`; other value → finding "unsupported preset_family"
- [X] T015 [US1] tools/repo_check/checks/gate_evidence.cpp self-test: positive Ninja fixture accepted; planted "ninja family with VS commands" and "unknown preset family" refused (update planted case count and needles)

## Phase 6: Polish

- [X] T016 docs/lab/engineering/process/regression-and-ci.md: section "Ninja gate (MG-1202)": precondition G-R8-10, exact Ninja gate command run from a checkout at the candidate commit, parity command, what the report means, install/cpack on VS
- [X] T017 Build (agent-ninja-release, token) and run the feature tests, `^(governance|docs)\.` and the touched-area tests (repo_check); record results in the report

## Dependencies

- T002 before T009-T012; T003-T005 before T007; T009-T012 before T013; T014 before T015; T016 after T003-T012.
- US1 and US2 are independent apart from the pins-digest format (T005 defines it, T011 reads it).

## Parallel examples

- T007 and T013 (different test files) once their scripts exist; T014/T015 (C++) beside T009-T012 (CMake).

## Implementation strategy

MVP: US1 (family recorded + gate-evidence acceptance) lets the lead record a Ninja gate; US2 then proves parity.

## Phase 7: Convergence

- [ ] T018 Lead run: one batch gate with `-DGATE_PRESET_FAMILY=windows-msvc-ninja` that passes all six default steps and whose manifest names the family, per SC-001 and the ledger acceptance (missing)
- [ ] T019 Lead run: `cmake/gate_family_parity.cmake` over that Ninja run and a Visual Studio gate run of the same commit, with `family-parity: PASS` and 0 differences, per SC-002 (missing)

## Phase 8: Convergence

- [X] T020 Add the two negatives of SC-003 that had none of their own to tests/governance/gate_family_parity_test.cmake: N13 a golden test not passed in both, N14 a property-check test that ran in one gate only; run governance.gate_family_parity (10 of 10 classes), per SC-003 and US2/AC4 (partial) (run 2026-12-24 in slot-2b at e184ec5595: governance.gate_family_parity passed, "PASS N13 ...", "PASS N14 ...", "gate_family_parity: OK (21 checks)", C:/GIT/MidiGenesis-tmp/group-logs/g3/test-1202-parity-verbose.log; the five MG-1202 governance tests passed, test-1202.log)

## Phase 9: Convergence

- [ ] T021 Put governance.gate_preset_family_manifest and governance.gate_family_parity in the gate's product scope (drop the full label, or add them to the gate scope by name in tests/gate_scope.cmake), so FR-001..FR-009 are proven by the gate and not only by CI, per FR-012 (partial)
- [x] T022 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.gate_evidence_negative no. 3728 Passed) Register a CTest that runs `mg_repo_check gate-evidence selftest` (the Ninja-family positive and the two planted refusals of T015) at 8d6b3e0d23 no test named governance.gate_evidence is registered, per FR-013, SC-006 (missing)
- [ ] T023 Restore the FR-011 text (Ninja gate run from a checkout at the candidate commit, the exact parity command, the G-R8-10 precondition) in a live reader: docs/lab/engineering/process/regression-and-ci.md no longer exists and docs/guides/build.md:591-598 gives only the gate command, per FR-011 (partial)

## Gate 4c review (2026-12-25)

- T018, T019, T021-T023 stay open: lead Ninja-gate and parity runs not recorded, two governance tests outside the gate scope, no registered gate-evidence self-test, FR-011 text has no live reader. Checklist second looks not done while these tasks are open.
