# Implementation Plan: Leak scan of a run record before it leaves the private results repo (MG-1324)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/spec.md`

## Summary

A new read-only command `mg_evidence record-scan <file-or-folder> [--personal FILE] [--account NAME] [--computer NAME]
[--json]` walks every regular file under the record (every entry of a stored zip through `zipRead`, zipstore.h) and
reports `<file>:<line>: <kind>` for four kinds: `key` (the text form of the secret-like rule of secret.cpp, factored into
a shared `secretLikeText` so the argv guard and the scan cannot drift), `request_id`, `absolute_path` and `personal`.
Matched text is never printed. Exit 0 only when every file was read and nothing was found; 5 on hits; 2 usage; 7 for a
missing or unreadable input, an empty folder, a compressed archive or entry, or a `.git` folder (cli.h exit table).
Plain character scanning, no `std::regex` on file text (platform.h `kRegexBoundsItsComplexity`: libstdc++ recursion on
long lines), as ne6_operator_scan.cpp does. One cmake-script test on a planted folder registers the ledger test name.

**Operator boundary**: running the scan on real MidiGenesis-out records and copying them out is operator work only; no
agent task reads MidiGenesis-out.

**Changed on 2026-12-23** (after an independent reading; spec Clarifications of that day, research R8 to R10): the scan
goes on past a part it cannot read, names it as not checked and exits 7 with the full report. Only files on a closed list
count as read. Names are checked and hidden, escapes are undone, `file://` and colon paths are found, and the personal
list may be UTF-16 or start with a byte order mark. The paragraph above holds otherwise.

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free, network-free)

**Primary Dependencies**: tools/evidence `cli.h` (Command, Args, EvidenceError, exit constants), `secret.h/.cpp`
(secret-like rule), `zipstore.h` (`zipRead`, stored archives only), `files.h`; `midigenesis/core/platform.h`
(`getEnv` for USERNAME/USER and COMPUTERNAME/HOSTNAME); mg_core Json for `--json`

**Storage**: none (read-only)

**Testing**: `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` (cmake -P script
tests/evidence/record_scan/record_scan.cmake over `$<TARGET_FILE:mg_evidence>`, PASS_REGULAR_EXPRESSION
"record scan: OK"); the existing argv-guard tests that exercise `secretLike` stay green after the refactor

**Target Platform**: Windows x64 of record; Linux/macOS development

**Project Type**: CLI tooling

**Performance Goals**: 1,000 small files under 10 s (SC-005)

**Constraints**: writes nothing, runs no program, opens no connection; never prints matched text; zero outbound
connections in tests (planted files only, no provider, no mock needed)

**Scale/Scope**: one new source file (~550 lines), a small secret.cpp refactor, the byte ranges of a zip's entries in
zipstore.h (an added field), two test scripts, CMake rows

**Shared with**: sibling experiment-runner ids MG-1322/1323/1326/1341/1350/1351/1352 also add commands to
tools/evidence/commands.cpp, sources to tools/evidence/CMakeLists.txt and tests to tests/evidence/CMakeLists.txt. This
feature owns only the `record-scan` command, `tools/evidence/record_scan.cpp`, `secretLikeText` and the
`tests/evidence/record_scan/` folder; append-only edits to the three shared lists.

## Constitution Check

- I Native toolchains: C++/CMake tool, no new language. PASS
- II Local-first, offline: no network, no program start; mg_evidence links no Qt. PASS
- III Safe optional integrations: no provider involved; nothing sent. PASS
- V Proportionate verification: one planted-folder script, the planted fault named in AC-1 is a test case. PASS
- VII Privacy: the report carries file, line and kind only; the personal list and environment names are never printed
  or written. PASS

Post-design re-check: PASS (no new dependency; the argv guard keeps its behaviour, proven by its existing tests).

## Project Structure

### Documentation (this feature)

```text
specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/record-scan.md
└── checklists/requirements.md, checklists/leak-scan.md
```

### Source Code (repository root)

```text
tools/evidence/secret.h, secret.cpp        # secretLikeText(text) shared by secretLike(argv) and the scan
tools/evidence/record_scan.cpp             # recordScanCommand(): walk, zip entries, four matchers, report
tools/evidence/commands.cpp                # all.push_back(recordScanCommand()) (shared list, append only)
tools/evidence/CMakeLists.txt              # record_scan.cpp (shared list, append only)
tests/evidence/record_scan/record_scan.cmake   # planted folder, every case, planted fault
tests/evidence/record_scan/not_clean.cmake     # 2026-12-23: every part the scan cannot read completely, by fault group
tests/evidence/CMakeLists.txt              # backlog.cap_0038.ac01_scan_record_before_leaving_private_r, evidence.record_scan_*
(no docs file: mg_evidence commands are documented by their --help summary and usage, cli.h Command)
```

**Structure Decision**: one new command in the existing tool; no library change outside tools/evidence.

## Splits

None (no GUI part; the operator's copy step stays manual).

## Complexity Tracking

None.

## Results

### Names with accents, 23 December 2026 (written, not compiled)

- Windows handed the options over in its 8-bit code page, so a name with accents was "checked" and never found. mg_evidence
  now carries the manifest mg_repo_check already has (`tools/repo_check/utf8_arguments.manifest`): all arguments are UTF-8.
  A `wmain` as in midigenesis_studio_core was not used: `role-passk` and `token-bound` open a path in the code page and would have broken.
- The manifest needs Windows 10 version 1903. On an older one a name with accents arrives in the old code page; it is then
  normally no valid UTF-8 and is refused, except letters the code page replaces by plain ones.
- Tried without compiling: a copy of the program built at 2cf87f1b84 with only the manifest put in passes every case of
  `evidence.record_scan_accented` but the four refusals; the same program without it fails 13 (a name found, `--personal`, the
  record folder, the refusals, and a crash when the program's own folder has an accent). Logs: accented-on-copy-with-manifest-only.log
  and accented-on-old-program-545254820d.log in C:/GIT/MidiGenesis-tmp/spec6-logs/g011.
- Still to run after the build: tasks T029 to T032.

### Second version (fix/g011-reader-faults, 5c415df0ad)

A scratch worktree, 23 December 2026, Release build of mg_evidence and the helper programs the tests start.

- `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` and all 10 `evidence.record_scan_*` tests pass. Of the 76 tests run
  for this feature and MG-1322, 74 pass. `governance.interface_index` and `governance.r6_test_honesty` fail because the programs they
  start or look for were not built here; they run in the batch gate. The 11 tests of this feature passed again at 2cf87f1b84,
  which adds the case of a zip comment of 16,710 bytes.
- `evidence.record_scan_colours`, `_length_bytes` and `_secrets` were red on the program before the second reading's fix
  (70f1795ae4); the zip entry comment was red on 2e0ce0fe5d.
- `evidence.record_scan_unreadable` ran as an ordinary user. Its skip for an administrator was not exercised.
- SC-005: 1,000 made-up JSON files (2.2 MB, no leak) are scanned in 0.6 to 1.6 s once they have been opened before. Freshly
  written files took 18.3, 11.3, 9.3 and 8.3 s on a machine at 100% load. A plain read of such files took 14.6, 6.7 and
  8.2 s, so the time goes to the first opening, not to the scan. A quiet machine was not available.
  Measured again on 2026-12-30 (T036): 1,000 made-up files of 2.1 MB, opened once before, took 211, 299 and 226 ms (exit 0,
  0 hits). Log: C:/GIT/MidiGenesis-tmp/closeout/mg1324-t036-sc005.log.
- The planted fault zip-comment first passed all 11 tests, because the short comment is also found another way. The long
  comment was added for it; the row below is the run with that case.
- Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/g011, listed in INDEX.txt there. Red on the old program: red-second-reading-on-70f1795ae4.log and
  red-entry-comment-on-2e0ce0fe5d.log; green: test-5c415df0ad.log and test-2cf87f1b84-1324-only.log; planted faults:
  plants/plant-1324-<name>.test.log; SC-005: sc005-times.log and sc005-fresh-files.log; known limits:
  limits-check-b6d3d8342a.log. The full build log of 70f1795ae4 and the build log of 2e0ce0fe5d are gone (written over).
- Planted faults, one at a time, each against the 11 tests of this feature (patches: C:/GIT/MidiGenesis-tmp/spec-handover):

| Planted fault | Red tests |
|---------------|-----------|
| folder-error | `evidence.record_scan_unreadable` |
| list-bom | `evidence.record_scan_personal_list` |
| utf16 | `evidence.record_scan_utf16` |
| after-colon | `evidence.record_scan_paths` |
| colour | `evidence.record_scan_colours` |
| compressed-passes | `evidence.record_scan_compressed` |
| file-url | `evidence.record_scan_paths` |
| link-silent | `evidence.record_scan_links` |
| midi-length | `evidence.record_scan_length_bytes` |
| names-shown | `evidence.record_scan_names` |
| no-unescape | `evidence.record_scan_paths`, `evidence.record_scan_secrets`, `evidence.record_scan_colours` |
| underscore | `evidence.record_scan_secrets`, `evidence.record_scan_names` |
| unknown-passes | `evidence.record_scan_compressed` |
| wav-field | `evidence.record_scan_length_bytes` |
| zip-comment | `evidence.record_scan_length_bytes` |
| zip-record | `evidence.record_scan_length_bytes` |

### First version

Log of its test: C:/GIT/MidiGenesis-tmp/spec6-logs/g011/first-version-1324-test.log. No log of the 368 ms timing was found.

Slot 2 (feat/r7-g011-privacy), 23 December 2026, Release build of mg_evidence only.

- `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` passes (commit 7ed5169d4d). On the first run the
  tool answered right and the test was wrong: the JSON is printed indented, and a refusal prints its code only with
  `--json`. Both were fixed in the test, not in the tool.
- The planted folder gives 11 files and 11 hits (key 2, request_id 2, absolute_path 3, personal 4), as planned.
- SC-005: 1,000 small synthetic files with one planted request id were scanned in 368 ms (exit 5, 1 hit, named
  `c500.json:1: request_id`), against the 10 s limit.
- `evidence.contract_options_tree` no longer names record-scan once its test program is rebuilt with the command.
- The interface index check reports no row for the new schema (its one defect, `mg.model_support/1`, is another
  feature's), so interface-index.json was not regenerated.
