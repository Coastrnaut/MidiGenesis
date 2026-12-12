# Tasks: No-Python policy test, narrow exceptions and Python build coupling retired (MG-1084)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/python-policy.md](contracts/python-policy.md), [quickstart.md](quickstart.md)

Start X06, after MG-1083, MG-1048, MG-1050, MG-1085 and research's F36 retirement. Builds and tests run through the
build and test tokens. Holdout paths are never listed or walked. Never edit gated `specs/` folders, `.autonomy/`,
`tools/ledger/repath.cpp`, frozen records or research files.

## Phase 1: Setup

- [ ] T001 Write `specs/1084-mg-1084-no-python-policy-retirement/evidence/python-before.tsv`: every tracked `.py`/`.pyw` file (any case) with its census class from `tests/governance/r8/python_census.tsv`, and every registered test whose command names a Python interpreter (from `ctest --show-only=json-v1`)
- [X] T002 Write `tests/governance/r8/python_exceptions.tsv` (columns `pattern class approval active sha256`): `.specify/` `spec-kit` (CLAUDE.md), the census's other exception rows by class (`daw-host`, `stats-oracle`, `theory-reference`, `citations`), one `historical` row per census historical file with its sha256, and the documentation system `parked` row with `active` = `no`

## Phase 2: Foundational

- [X] T003 Plant inputs (as in-process temporary trees of the python-policy self-test, not a fixture folder: nothing to keep in sync): one active `.py`, one `.PYW`, one test command naming `python3`, one naming a path ending `python.exe`, one with `Python3_EXECUTABLE`, one unapproved exception, one stale exception, one historical file with a changed sha256, one census row not allowed, one retirement row with an empty reason

## Phase 3: User Story 1 - policy rejects active Python (P1)

**Independent test**: the self-test names every planted item; the real tree passes.

- [X] T004 [US1] Implement the `python-policy` subcommand in `tools/repo_check/checks/python_policy.cpp` (inputs `--files --tests --exceptions --census --retirement`; finding kinds `python-file`, `python-test`, `unapproved-exception`, `stale-exception`, `historical-changed`, `historical-active`, `census-mismatch`, `retirement-invalid`; exit 0 none, 1 findings, 2 unreadable input) (checks/*.cpp is globbed and MG_REPO_CHECK registers the subcommand, so main.cpp and CMakeLists.txt need no edit)
- [X] T005 [US1] Register `governance.r8_no_python_selftest` (passes only when every planted case of T003 fails with its finding) in `tests/repo_check/batches/r8-mg1084.cmake`, with its parity record `tests/repo_check/parity/r8-mg1084.json` and its row in `tests/governance/dispositions.json`
  (Note 2026-12-12: written and compiled; run deferred to the final test run. Its row in tests/test-audit.tsv is owed)
- [ ] T005b [US1] Register `governance.r8_no_python` (a `cmake -P` driver writes the test listing to a file, then runs the check on the tracked-file list with `--tests`) in the change where it passes on the tree (FR-009; blocked: 170 census pending rows of MG-1083/MG-1085/MG-1084)

## Phase 4: User Story 2 - exceptions narrow and checked (P1)

**Independent test**: unapproved, stale and changed-historical planted rows fail; the real exception file passes.

- [X] T006 [US2] In `tools/repo_check/checks/python_policy.cpp` fix the approved set to the classes of FR-003 with their patterns; an active entry admitting no file is `stale-exception`; any other entry is `unapproved-exception`; a `historical` row whose sha256 differs or whose path a test runs is `historical-changed` or `historical-active`; a census row that is neither gone, an allowed exception nor historical is `census-mismatch` (FR-011)

## Phase 5: User Story 3 - coupling retired (P2)

**Independent test**: no Python lookup, variable, setter or CI step remains; the gate steps pass without Python on PATH.

- [ ] T007 [US3] Once `governance.r8_no_python` passes on the tree, and after recording output-byte, exit-code and planted-failure parity per removed line in evidence/parity.md, remove `find_package(Python3)` from `tests/core/CMakeLists.txt`, `tests/governance/CMakeLists.txt`, `tests/mcp/CMakeLists.txt` and every remaining `Python3_EXECUTABLE` use under `tests/` and `cmake/` (shared-file order S7 after MG-1083)
- [ ] T008 [US3] Remove the `PYTHONDONTWRITEBYTECODE` setter from the root `CMakeLists.txt` (S5 after MG-1081); keep `tests/evidence/freeze_env` reading the frozen record value
- [ ] T009 [US3] Remove every setup-python step, `MG_PYTHON3` export and `-DPython3_EXECUTABLE` argument from `.github/workflows/windows-ci.yml`, `linux-ci.yml` and `macos-ci.yml`
- [ ] T010 [US3] Write `tests/governance/r8/python_retirement.tsv` (columns `file line removed_text last_commit reason keeping_test`), one row per line removed by T007-T009, each with a non-empty reason and `-` or a registered keeping test

## Phase 6: Polish

- [ ] T011 Build Release; confirm the check reads only its input files and finishes in under 10 s on the tree (plan performance goal); run through the test token `ctest -R "^(governance|docs)\.|^repo_check\."` and the tests of touched `tests/` folders; all pass
- [ ] T012 Run the gate (configure, build-release, test-release, core-configure, core-build-release, core-test-release) with Python removed from PATH and `Python3_EXECUTABLE` unset; record the PATH in the gate log (FR-008); write quickstart results to `evidence/quickstart.txt`

## Dependencies

T001-T002 before T003. T003 before T004-T006. `governance.r8_no_python_selftest` may land first; register
`governance.r8_no_python` (T005) only in the change where it passes on the tree, so main never carries a failing
test (FR-009). US1 and US2 share `python_policy.cpp` (sequential). T007-T010 only after
`governance.r8_no_python` passes on the real tree. T011-T012 last.

## Parallel opportunities

T002 and T003 touch different files ([P] in practice). T007, T008 and T009 touch different files once US1/US2 pass.

## Implementation strategy

MVP: US1 with US2 (the guard and its exceptions). US3 retires the coupling once the guard passes.
- Paused 2026-12-12 (lead scope change): predecessors MG-1048 and MG-1050 pending. State: implement in progress; T001 (files part), T002-T006 done; T001 tests part, T005b, T007-T012 open.
