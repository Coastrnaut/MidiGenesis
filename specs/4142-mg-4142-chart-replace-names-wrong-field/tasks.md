# Tasks: chart-replace names the wrong field (MG-4142)

**Targeted tests**: `^cli\.(replace_errors|chart_replace|exit_codes|chart_legacy_reader|cli_faults_bytes)$`

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/replace-entry-refusals.md](contracts/replace-entry-refusals.md)
**Agent scope**: planted requests on tests/fixtures/chart/funk-002.mgchart; no provider, no build before the gate ends.

## Phase 1: Setup (branch-wide byte proof, shared with MG-4141, MG-4143, MG-4144, MG-4115)

- [X] T001 Create tests/cli/cli_faults_bytes.cmake (inputs -DEXE -DSRC -DEXPECTED -DWORK, -DRECORD=ON writes): for each chart under ${SRC}/tests/fixtures/chart (funk-002 funk, industrial-035 industrial, identity/parent funk) run `midi-export --dialect D --out` with and without `--sound-programs`; run the `chart-replace --help` example filled from chart-extract (as in tests/cli/replace_errors.cmake AC-2); run chart-write and chart-morph on funk-002 section 2 lane BASS with `--transpose 0` and `--transpose 2`; write one line `name<TAB>exit<TAB>sha256` per written file into ${WORK}/actual.tsv and compare with ${EXPECTED} byte for byte; print `cli_faults_bytes: OK`
- [X] T002 Register `cli.cli_faults_bytes` in tests/cli/CMakeLists.txt beside cli.chart_bytes_mg3527 (line 2405) with -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/cli/expected/cli_faults_bytes.tsv, PASS_REGULAR_EXPRESSION "cli_faults_bytes: OK", TIMEOUT 600
- [X] T003 After the batch-P gate ends: copy the gate's `midigenesis` executable and its runtime folder (fb5dd0b012) to the scratchpad, record tests/cli/expected/cli_faults_bytes.tsv with `-DRECORD=ON -DEXE=<copy>`, and commit the expected file before any build of this branch; never re-record it to pass

## Phase 2: User Story 1 - a malformed entry names its field (P1)

**Independent test**: cases (e)-(i) of cli.replace_errors.

- [X] T004 [US1] Add cases to tests/cli/replace_errors.cmake (each written with one field per line so the line is known): (e) scopes entry without `section` → exit 5, `e.json line N: [chart.replace.field] scopes[0]: the field section is missing` with N the line where the entry starts; (f) lanes entry with `section` → exit 5, `lanes[0].section: a lanes entry replaces the whole lane and has no section`; (g) stray `velocity` in a lanes entry → exit 5, `lanes[0].velocity: unexpected field`; (h) lanes entry without `notes` → exit 5, `lanes[0]: the field notes is missing`; (i) `lanes: [7]` → exit 5, `lanes[0]: each lanes entry is an object`; planted: each case also asserts the error has no `Unknown lane` and the status is not 2; none writes --out
- [X] T005 [US1] In src/mgl/chart_writer.cpp `replaceChart`, add a lambda `entryShape(const Json& entry, const std::string& where, bool scope) -> Status` before the lanes loop: not an object → `chart.replace.field` "<where>: each <lanes|scopes> entry is an object {lane, [section, ]notes[, generated]}"; a key outside the allowed set (lanes: lane, notes, generated; scopes: lane, section, notes, generated) → "<where>.<key>: unexpected field (a ... entry holds ...)", with the lanes `section` text of the contract; a missing required key in the order lane, section, notes → "<where>: the field <key> is missing (...)"; `lane` not a string → "<where>.lane: a lane code string"
- [X] T006 [US1] Call `entryShape` first in the lanes loop (chart_writer.cpp:1459-1464) and in the scopes loop (1503-1508), then keep `if (li < 0) return R::fail("chart.replace.lane", where + ": Unknown lane: " + code)`; remove the size test from those conditions; leave every other statement unchanged

## Phase 3: User Story 2 - unknown lane stays a bad argument (P1)

- [X] T007 [US2] Add case (j) to tests/cli/replace_errors.cmake: `{"lane":"NOPE","notes":[one note]}` in lanes and in scopes (with section 3) → exit 2, `[chart.replace.lane] ... Unknown lane: NOPE`

## Phase 4: User Story 3 - the other entry refusals are covered (P2)

- [X] T008 [US3] Add cases (k)-(m) to tests/cli/replace_errors.cmake: (k) a note `{start, duration, pitch}` and a note with pitch 200 → exit 5 `[chart.replace.note] lanes[0].notes[0]: BASS: each note is`; (l) a scopes note at start -1 relative and a lanes note past the song end → exit 5 `lies outside its range`; (m) scopes section 0, section listed twice, the same lane twice in lanes, a lane in both lanes and scopes → exit 5 `[chart.replace.request]` with `section out of range`, `section listed twice`, `Lane listed twice`, `is in both lanes and scopes`

## Phase 5: Polish

- [X] T009 Run the targeted regex through the test token after the one build of the branch, made once all five ids are implemented; record per test (2026-12-24, group 2, slot-2b at the group branch: cli.replace_errors, cli.chart_replace, cli.exit_codes, cli.chart_legacy_reader passed, C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log; cli.cli_faults_bytes passed, test-3.log)
- [X] T010 Converge table in converge.md: each FR, SC and AC with the code line and the assertion read (converge.md of 2026-12-22 holds it; its "open: T003, T009" are now run)

## Dependencies

T001-T003 before any build of the branch. T004 and T007-T008 (tests) before T005-T006 (code). T009 after the gate and the
one build. US1 and US2 share replace_errors.cmake (one file, in order).

## Parallel examples

T001-T002 (byte proof) and T004 (cases) touch different files.

## Implementation strategy

Tests first with the planted old message, then the shape check, then the single build of the whole branch.
