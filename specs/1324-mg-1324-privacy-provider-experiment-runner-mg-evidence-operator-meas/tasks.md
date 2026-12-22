# Tasks: Leak scan of a run record before it leaves the private results repo (MG-1324)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/record-scan.md, quickstart.md

**Test regex (targeted run)**: `^(backlog\.cap_0038\.ac01_scan_record_before_leaving_private_r|evidence\.r7_transcript|governance\.(interface_index|r6_test_honesty|cmake_script_policy))$`

**Operator boundary**: no task reads, scans or copies real MidiGenesis-out records; every test uses planted folders
created by the test script in its build work folder.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/RESUME.md

## Phase 2: Foundational

- [ ] T002 Factor the secret-like rule into `secretLikeText(std::string_view text)` (character tests, no std::regex on file text; research R2) in tools/evidence/secret.h and tools/evidence/secret.cpp, adding the text option-name form: a field or `name=`/`name:` whose name ends in key, token, password or secret followed by "a string value of at least 8 characters that is not a 40- or 64-character lower-case hex digest"; keep `secretLike(argv)` answering exactly as before (it may call the shared word rules)

## Phase 3: User Story 1 - a clean record passes, a leaking record is stopped (P1)

**Independent test**: `backlog.cap_0038.ac01_scan_record_before_leaving_private_r`

- [ ] T003 [US1] Create tools/evidence/record_scan.cpp with `recordScanCommand()` (name `record-scan`, schema `mg.evidence.record_scan/1`, value options `personal`, `account`, `computer`, one positional): walk the record (file or folder, sorted relative paths with `/`), split each file at LF, run the four matchers per line and collect Hit {file, line, kind} with kinds exactly `key`, `request_id`, `absolute_path`, `personal`
- [ ] T004 [US1] Matchers in tools/evidence/record_scan.cpp: `key` via `secretLikeText`; `request_id` = `req_`/`msg_` + 16 or more [A-Za-z0-9] or the value of a `request-id`, `x-request-id`, `request_id` field or header (case-insensitive name); `absolute_path` = `X:\`/`X:/` not after a letter or digit, `\\host\`, `/home/`, `/Users/`, `/root/`, `/mnt/<letter>/`, `/<letter>/` + a path character, skipping `scheme://` URLs (research R4); `personal` = account and computer names (`mg::platform::getEnv` USERNAME/USER and COMPUTERNAME/HOSTNAME, replaced by non-empty `--account`/`--computer`; whole word, case-insensitive, "at least 3 characters", else `short`), any e-mail, every personal-list entry (blank and `#` lines ignored; an entry under 3 characters is exit 2)
- [ ] T005 [US1] Report in tools/evidence/record_scan.cpp per contracts/record-scan.md: text lines `<file>:<line>: <kind>` sorted by file, line, kind plus the summary line; `--json` result object with schema, files, hits, by_kind (all four keys), account_name/computer_name (`checked`, `short` or `unavailable`, never the name), personal_list count and findings; exit 0 with 0 hits, `Outcome{5, result, text}` on hits; no matched text, names or list entries in any output
- [ ] T006 [US1] Register the command: `Command recordScanCommand();` declaration and `all.push_back(recordScanCommand()); // MG-1324 (record_scan.cpp)` in tools/evidence/commands.cpp (append only; shared list), record_scan.cpp in tools/evidence/CMakeLists.txt (append only)

## Phase 4: User Story 2 - the scan cannot pass by seeing less (P1)

**Independent test**: `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` (input-error cases)

- [ ] T007 [US2] Input refusals in tools/evidence/record_scan.cpp: missing record, unreadable entry or missing personal list → exit 7 `evidence.record_scan.input` naming the relative entry only; a folder with no regular file → exit 7 `evidence.record_scan.input`; a `.git` folder anywhere under the record → exit 7 `evidence.record_scan.repository`
- [ ] T008 [US2] Archives in tools/evidence/record_scan.cpp: a file starting `PK\x03\x04` is read with `zipRead` (tools/evidence/zipstore.h) and each entry scanned as `<zip>!<entry>`; `ZipReadError::Unsupported`, gzip (`\x1f\x8b`) and 7z (`7z\xbc\xaf\x27\x1c`) → exit 7 `evidence.record_scan.compressed`; other binary files scanned as bytes

## Phase 5: Tests

- [ ] T009 [US1] [US2] Create tests/evidence/record_scan/record_scan.cmake (first line `cmake_minimum_required(VERSION 3.25)`): plant in `${WORK}` a clean file, one file per leak kind (key `sk-ant-...`, request id `req_` + 24 chars, path `C:/Users/planted/x`, e-mail and a list entry, account name via `--account plantedacct`), a hash-only file (64-hex digest and 40-hex digest, no hit), a URL-only file (no hit), a nested leak, a stored zip with a leaking entry (checked-in fixture tests/evidence/record_scan/fixtures/stored.zip holding only a planted request id and path, never a key-like string, so repository secret scanning is not tripped; every key-like value is assembled at run time by string concatenation), a compressed zip made at run time with `file(ARCHIVE_CREATE ... FORMAT zip)` (deflate), a `.git` folder case and an empty folder; assert every exit code, every `<file>:<line>: <kind>` line, that no planted secret, name or list entry appears in stdout or stderr (text and `--json`), and that `file(SHA256 ...)` of every planted file is unchanged; planted fault: run the same assertion function on the expected set of a keys-only scan and require it to fail on 3 of 4 kinds; print `record scan: OK`
- [ ] T010 Register `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` in tests/evidence/CMakeLists.txt (`-DEXE=$<TARGET_FILE:mg_evidence> -DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0038_scan -DSRC=${CMAKE_CURRENT_LIST_DIR}/record_scan`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "record scan: OK"); add a row to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it; no honesty-reasons entry (driver is mg_evidence via cmake -P, as the cap_0039 tests)

## Phase 6: Polish

- [ ] T011 Write the `record-scan` summary and usage strings (shown by `mg_evidence --help`; mg_evidence has no docs file) in tools/evidence/record_scan.cpp per contracts/record-scan.md; run the interface index check (`-DMODE=check`) and regenerate tests/resources/generated/reference/interfaces/interface-index.json only if it reports the new schema literal
- [ ] T012 Build `mg_evidence` only, run the test regex above (and a 1,000-file planted folder timing for SC-005 recorded in plan Results), fill plan Results in specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → T005 → T006; T007 and T008 after T003; T009 after T005..T008; T010 after T009; T011, T012 last.
Parallel: T007 and T008 touch the same file (sequential); T009's fixture files [P] with T007/T008.

## Strategy

MVP is US1 (AC-1 with the planted fault). US2 closes the "scan passes by seeing less" holes. No splits.
