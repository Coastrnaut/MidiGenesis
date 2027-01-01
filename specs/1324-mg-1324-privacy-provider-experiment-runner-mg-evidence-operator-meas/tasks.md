# Tasks: Leak scan of a run record before it leaves the private results repo (MG-1324)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/record-scan.md, quickstart.md

**Test regex (targeted run)**: `^(backlog\.cap_0038\.ac01_scan_record_before_leaving_private_r|evidence\.r7_transcript|governance\.(interface_index|r6_test_honesty|cmake_script_policy))$`

**Operator boundary**: no task reads, scans or copies real MidiGenesis-out records; every test uses planted folders
created by the test script in its build work folder.

## Phase 1: Setup

- [x] T001 Write RESUME.md (stage, open tasks) in specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/RESUME.md

## Phase 2: Foundational

- [x] T002 Factor the secret-like rule into `secretLikeText(std::string_view text)` (character tests, no std::regex on file text; research R2) in tools/evidence/secret.h and tools/evidence/secret.cpp, adding the text option-name form: a field or `name=`/`name:` whose name ends in key, token, password or secret followed by "a string value of at least 8 characters that is not a 40- or 64-character lower-case hex digest"; keep `secretLike(argv)` answering exactly as before (it may call the shared word rules)

## Phase 3: User Story 1 - a clean record passes, a leaking record is stopped (P1)

**Independent test**: `backlog.cap_0038.ac01_scan_record_before_leaving_private_r`

- [x] T003 [US1] Create tools/evidence/record_scan.cpp with `recordScanCommand()` (name `record-scan`, schema `mg.evidence.record_scan/1`, value options `personal`, `account`, `computer`, one positional): walk the record (file or folder, sorted relative paths with `/`), split each file at LF, run the four matchers per line and collect Hit {file, line, kind} with kinds exactly `key`, `request_id`, `absolute_path`, `personal`
- [x] T004 [US1] Matchers in tools/evidence/record_scan.cpp: `key` via `secretLikeText`; `request_id` = `req_`/`msg_` + 16 or more [A-Za-z0-9] or the value of a `request-id`, `x-request-id`, `request_id` field or header (case-insensitive name); `absolute_path` = `X:\`/`X:/` not after a letter or digit, `\\host\`, `/home/`, `/Users/`, `/root/`, `/mnt/<letter>/`, `/<letter>/` + a path character, skipping `scheme://` URLs (research R4); `personal` = account and computer names (`mg::platform::getEnv` USERNAME/USER and COMPUTERNAME/HOSTNAME, replaced by non-empty `--account`/`--computer`; whole word, case-insensitive, "at least 3 characters", else `short`), any e-mail, every personal-list entry (blank and `#` lines ignored; an entry under 3 characters is exit 2)
- [x] T005 [US1] Report in tools/evidence/record_scan.cpp per contracts/record-scan.md: text lines `<file>:<line>: <kind>` sorted by file, line, kind plus the summary line; `--json` result object with schema, files, hits, by_kind (all four keys), account_name/computer_name (`checked`, `short` or `unavailable`, never the name), personal_list count and findings; exit 0 with 0 hits, `Outcome{5, result, text}` on hits; no matched text, names or list entries in any output
- [x] T006 [US1] Register the command: `Command recordScanCommand();` declaration and `all.push_back(recordScanCommand()); // MG-1324 (record_scan.cpp)` in tools/evidence/commands.cpp (append only; shared list), record_scan.cpp in tools/evidence/CMakeLists.txt (append only)

## Phase 4: User Story 2 - the scan cannot pass by seeing less (P1)

**Independent test**: `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` (input-error cases)

- [x] T007 [US2] Input refusals in tools/evidence/record_scan.cpp: missing record, unreadable entry or missing personal list → exit 7 `evidence.record_scan.input` naming the relative entry only; a folder with no regular file → exit 7 `evidence.record_scan.input`; a `.git` folder anywhere under the record → exit 7 `evidence.record_scan.repository`
- [x] T008 [US2] Archives in tools/evidence/record_scan.cpp: a file starting `PK\x03\x04` is read with `zipRead` (tools/evidence/zipstore.h) and each entry scanned as `<zip>!<entry>`; `ZipReadError::Unsupported`, gzip (`\x1f\x8b`) and 7z (`7z\xbc\xaf\x27\x1c`) → exit 7 `evidence.record_scan.compressed`; other binary files scanned as bytes

## Phase 5: Tests

- [x] T009 [US1] [US2] Create tests/evidence/record_scan/record_scan.cmake (first line `cmake_minimum_required(VERSION 3.25)`): plant in `${WORK}` a clean file, one file per leak kind (key `sk-ant-...`, request id `req_` + 24 chars, path `C:/Users/planted/x`, e-mail and a list entry, account name via `--account plantedacct`), a hash-only file (64-hex digest and 40-hex digest, no hit), a URL-only file (no hit), a nested leak, a stored zip with a leaking entry (checked-in fixture tests/evidence/record_scan/fixtures/stored.zip holding only a planted request id and path, never a key-like string, so repository secret scanning is not tripped; every key-like value is assembled at run time by string concatenation), a compressed zip made at run time with `file(ARCHIVE_CREATE ... FORMAT zip)` (deflate), a `.git` folder case and an empty folder; assert every exit code, every `<file>:<line>: <kind>` line, that no planted secret, name or list entry appears in stdout or stderr (text and `--json`), and that `file(SHA256 ...)` of every planted file is unchanged; planted fault: run the same assertion function on the expected set of a keys-only scan and require it to fail on 3 of 4 kinds; print `record scan: OK`
- [x] T010 Register `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` in tests/evidence/CMakeLists.txt (`-DEXE=$<TARGET_FILE:mg_evidence> -DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0038_scan -DSRC=${CMAKE_CURRENT_LIST_DIR}/record_scan`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "record scan: OK"); add a row to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it; no honesty-reasons entry (driver is mg_evidence via cmake -P, as the cap_0039 tests)

## Phase 6: Polish

- [x] T011 Write the `record-scan` summary and usage strings (shown by `mg_evidence --help`; mg_evidence has no docs file) in tools/evidence/record_scan.cpp per contracts/record-scan.md; run the interface index check (`-DMODE=check`) and regenerate tests/resources/generated/reference/interfaces/interface-index.json only if it reports the new schema literal
- [x] T012 Build `mg_evidence` only, run the test regex above (and a 1,000-file planted folder timing for SC-005 recorded in plan Results), fill plan Results in specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → T005 → T006; T007 and T008 after T003; T009 after T005..T008; T010 after T009; T011, T012 last.
Parallel: T007 and T008 touch the same file (sequential); T009's fixture files [P] with T007/T008.

## Strategy

MVP is US1 (AC-1 with the planted fault). US2 closes the "scan passes by seeing less" holes. No splits.

## Phase 7: Convergence

The code and tests of T013 to T021 (commit 5da2599d08) were first built and run on 23 December 2026 (74 of 76 tests pass at 5c415df0ad; the other two need programs outside this build, see plan.md Results). A box is
ticked only after the build and the named test have passed. The tests are new, so configure first; targets `mg_evidence mg_kit_hex2bin`.

- [x] T013 Name every folder and file that cannot be read, go on with the rest and exit 7 (tools/evidence/record_scan.cpp `Scan::folder`, `Scan::file`); `evidence.record_scan_unreadable` per FR-007 (contradicts)
- [x] T014 Read a personal list with a byte order mark or in UTF-16 and refuse one that is no text (`readPersonal`, `readText`); `evidence.record_scan_personal_list` per FR-005, FR-007 (contradicts)
- [x] T015 Search UTF-16 files, with and without a byte order mark (`readText`, `fromUtf16`); `evidence.record_scan_utf16` per FR-001, FR-010 (missing)
- [x] T016 Name compressed, damaged and unknown files as not checked, also inside a stored zip (`compressed`, `Scan::zip`, `Scan::entry`; tools/evidence/zipstore.cpp `spans`); `evidence.record_scan_compressed` per FR-010 (contradicts)
- [x] T017 Find `file://` URLs and paths after a colon or an option, without hits on web URLs and relative paths (`findUrls`, `afterOption`, `absolutePath`); `evidence.record_scan_paths` per FR-004 (partial)
- [x] T018 Find keys, request ids and personal strings in escaped text and single quotes (`unescapeOnce`, `requestId`, tools/evidence/secret.cpp `namedValue`); `evidence.record_scan_secrets` per FR-002, FR-003 (partial)
- [x] T019 Check file and folder names and hide a name that holds a leak (`Scan::shownName`); `evidence.record_scan_names` per FR-006 (contradicts)
- [x] T020 Name links and junctions as not checked and do not follow them (`Scan::folder`); `evidence.record_scan_links` per FR-007 (missing)
- [x] T021 Run the changed `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` (a deflated zip is now named as not checked) per FR-010, SC-001 (partial)
- [x] T022 Show that each planted fault of C:/GIT/MidiGenesis-tmp/spec-handover/planted-1324-*.patch turns its test red, on a scratch copy only per SC-006 (missing)
- [x] T023 Measure a scan of 1,000 small files again and write it into plan.md Results per SC-005 (partial)

## Phase 8: Convergence

From the independent reader's second reading of 23 December 2026. Red on the old program first, then built and run at 5c415df0ad.

- [x] T024 Search a line also with its terminal codes left out and replaced by a space (tools/evidence/record_scan.cpp `terminalText`); `evidence.record_scan_colours` per FR-001 (partial)
- [x] T025 Search the text of every MIDI event and every WAV field by itself (`midiTexts`, `wavTexts`); `evidence.record_scan_length_bytes` per FR-001 (partial)
- [x] T026 Search the comment of a zip and of each of its entries without the bytes beside it (`Scan::zip`); `evidence.record_scan_length_bytes` per FR-001, FR-010 (partial)
- [x] T027 Let `_` separate words in contents as in names (`wholeWord`); `evidence.record_scan_secrets`, `evidence.record_scan_names` per FR-005 (partial)
- [x] T028 Show that the planted faults colour, midi-length, wav-field, zip-comment, zip-record and underscore turn these tests red, on a scratch copy only per SC-006 (missing)

Logs of T001 to T028 (one line per file in C:/GIT/MidiGenesis-tmp/spec6-logs/g011/INDEX.txt): T009 and T012 first-version-1324-test.log;
T013 to T021 test-70f1795ae4.log and test-5c415df0ad.log; T022 and T028 plants/plant-1324-<name>.test.log; T023 sc005-times.log
and sc005-fresh-files.log; T024 to T027 red-second-reading-on-70f1795ae4.log, red-entry-comment-on-2e0ce0fe5d.log,
test-5c415df0ad.log and test-2cf87f1b84-1324-only.log. The other tasks are texts and code without a run of their own.

## Phase 9: Convergence

From trying the known limits on 23 December 2026: a name with accents was called "checked" and never found. Written, not compiled;
a box is ticked only after the build and the named test have passed. The test and a manifest are new, so configure first.

- [X] T029 (2026-12-25: tools/evidence/CMakeLists.txt:244-247 links cmake/utf8_arguments.manifest; evidence.record_scan_accented Passed in windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's) Take the arguments as UTF-8 on Windows, so that a name or path with accents reaches every command unchanged (tools/evidence/CMakeLists.txt, manifest tools/repo_check/utf8_arguments.manifest); `evidence.record_scan_accented` per FR-005 (contradicts)
- [X] T030 (2026-12-25: tools/evidence/record_scan.cpp:454-463; the refusal is asserted in tests/evidence/record_scan/not_clean.cmake:509-524, evidence.record_scan_accented, same run) Refuse an account or computer name that cannot be read as text with `evidence.record_scan.name`, exit 7 (tools/evidence/record_scan.cpp `nameState`); `evidence.record_scan_accented` per FR-005, FR-007 (missing)
- [X] T031 (2026-12-25: every evidence test of windows-ci run 51726190600 Passed, none failed or was skipped) Run all `evidence.` tests with the built program, because the manifest applies to every command of mg_evidence per plan: Structure Decision (partial)
- [x] T032 (outside reader: `closeout/reads-plants-a.md` section 2, sha256 269e2aa154; logs plant-MG-1324-n058 and plant-MG-1324-2a-ansi-arguments, each red and green again) Show that the planted faults ansi-arguments (the code before T029 and T030; configure after applying it) and unreadable-name turn `evidence.record_scan_accented` red, on a scratch copy only per SC-006 (missing)

## Phase 10: Convergence

- [x] T033 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: evidence.record_scan_unreadable no. 5053 and evidence.record_scan_compressed no. 5056 Passed in the gate) Bring evidence.record_scan_unreadable and evidence.record_scan_compressed into the gate (a false "0 hits" is the worst failure of this scan) per FR-007, FR-010 and SC-006 (partial)
- [x] T034 (the same log, evidence.record_scan_paths no. 5057 and evidence.record_scan_secrets no. 5058 Passed) Bring evidence.record_scan_paths and evidence.record_scan_secrets into the gate per FR-002, FR-003 and FR-004 (partial)
- [x] T035 (the same log, evidence.record_scan_personal_list no. 5054, _utf16 no. 5055, _names no. 5059 and _accented no. 5063 Passed) Bring evidence.record_scan_personal_list, _utf16, _names and _accented into the gate per FR-005, FR-006 and T029-T032 (partial)
- [X] T036 Measure SC-005 (1,000 files under 10 s) once and record it in plan.md Results per SC-005 (missing) (2026-12-30: 211 to 299 ms, C:/GIT/MidiGenesis-tmp/closeout/mg1324-t036-sc005.log)

## Gate 4c review (2026-12-25)

- T032-T036 stay open (T029-T031 are built, contrary to the first reading, and closed later the same day from the CI full run): six evidence.record_scan tests outside the gate, SC-005 timing not measured; the checklist outcome item stays open with them.
