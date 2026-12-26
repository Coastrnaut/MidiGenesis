# Feature Specification: Restore's report knows the transcript cipher

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4608 (T1 privacy; decision 446, dialogue B; research R155 row c14 at fc642405e1). "Restore's archive-open report has no cipher,
so every transcript counts as protected." Repairs the archive-open report of MG-2535 (MG-490) as written by the command line.

## Words

- **Restore**: `midigenesis_ws restore`, which opens a backup or portable archive as a workspace and prints what the copy lost.
- **Archive-open report**: the lines "transcripts unavailable: N (excluded by the archive: a, protected, cannot be opened here: b, never
  recorded: c)" and the JSON field `archive_open_report`.
- **Kept transcript**: an opted-in, encrypted transcript (MG-491) inside the restored copy.
- **Openable here**: the transcript's cipher scheme is this computer's, its stored hash matches its ciphertext, this account can
  decrypt it, and the decrypted bytes start with the transcript header `MGTX1` (the report's own test,
  src/workspace/archive_open_report.cpp:43-49). A test sets this up by keeping one transcript with the test cipher of the same scheme and
  one with a stand-in of another scheme.
- **Never recorded**: an exchange in a copy whose transcripts were not excluded, but which has no transcript (transcripts were off).

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- The restore command builds the report without a cipher (src/cli_ws/ws_cli.cpp:973). Without one, every kept transcript is counted as
  "protected, cannot be opened here" (include/midigenesis/workspace/archive_open_report.h:45-48; src/workspace/archive_open_report.cpp:42-51,
  :92).
- The restore command is the only caller of the report (a search of src at the copy's commit finds no other). The studio uses this
  platform's cipher for its own transcript notice (src/gui/copy_notice.cpp:31, `makePlatformTranscriptCipher`,
  include/midigenesis/qt/transcript_cipher.h:42), so the cipher the restore needs exists and is used elsewhere.
- The restore command's library already links the Qt support library that holds that cipher (src/cli_ws/CMakeLists.txt:13).
- So the command line tells the person their own transcripts cannot be opened on their own computer.

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: Does the report open or print any transcript text? → A: No. It only tries the cipher to count; nothing is printed or written
  (the report counts only).
- Q: What does a platform without a cipher (Linux, macOS today) report? → A: "protected, cannot be opened here", as today; the
  unavailable cipher never counts a transcript as openable.
- Q: Which ways in does this cover? → A: Both sources of the restore command, a backup folder and an `.mgarchive` file (each `--into NEWDIR`;
  src/cli_ws/ws_cli.cpp:953-960 share the report).
- Q: Does a failure of the cipher change the restore's exit code? → A: No. The report is read-only and never undoes the restore or
  changes the exit code (ws_cli.cpp:963-964 rule stays).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The command line counts only truly protected transcripts (Priority: P1)

A person restores a backup on the computer and account that kept its transcripts. Today the command line says every transcript is
protected and cannot be opened here. With this feature it counts only the ones this account cannot open.

**Why this priority**: a privacy and data statement is wrong: the person is told their transcripts are locked away when they are
readable on this computer (T1).

**Independent Test**: restore a test archive with known transcripts through the command, and compare text and JSON with what the
archive holds.

**Acceptance Scenarios**:

1. **Given** an archive with one transcript kept by this account and one kept under another cipher scheme, **When** the person runs
   `midigenesis_ws restore` on it, **Then** the text and the JSON report 1 protected and do not count the openable one as unavailable.
2. **Given** a backup folder of the same song, **When** it is restored with `--into NEWDIR`, **Then** the counts are the same.
3. **Given** an archive made without transcripts, **When** it is restored, **Then** the report says "excluded by the archive" as today.
4. **Given** a platform without a cipher, **When** the archive is restored, **Then** both transcripts count as protected.
5. **Given** a backup folder (transcripts not excluded) with one AI exchange that has no transcript, **When** it is restored, **Then** the
   report says "never recorded: 1" as today.

### Edge Cases

- A transcript whose stored hash does not match its ciphertext: protected (not openable), as the report already counts it (archive_open_report.cpp:46).
- A damaged store: the report is left out and the restore result and exit code are unchanged.
- Many transcripts: counting decrypts each once in memory and keeps no plain text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The restore command MUST build the archive-open report with this platform's transcript cipher, for both sources (a
  backup folder and an `.mgarchive` file).
- **FR-002**: The counts in the text lines and the JSON field MUST match what the copy holds: openable ones are not counted as unavailable.
- **FR-003**: Without a usable cipher, transcripts MUST count as protected (never as openable).
- **FR-004**: The report MUST NOT print, log or write any transcript text; decrypted text lives only in memory for the count.
- **FR-005**: The report MUST NOT change the restore's result or exit code.
- **FR-006**: A test MUST restore an archive with one openable and one foreign-scheme transcript and check text and JSON counts.

### Key Entities

- **Archive-open report**: counts of exchanges, music lost, transcripts excluded / protected / never recorded, records left out.

## Success Criteria *(mandatory)*

- **SC-001**: For the two-transcript archive, the command line reports exactly 1 protected transcript (today 2).
- **SC-002**: The counts are right on 100% of the test archives (with transcripts, without, foreign scheme), for both restore sources.
- **SC-003**: A planted fault (cipher left out again) turns exactly the FR-006 test red on Windows; the core counting test
  (tests/core_standalone/archive_open_report_check.cpp) passes its own cipher and stays green. This plant is Windows-only: on Linux and
  macOS the platform cipher is unavailable, so the FR-006 test expects 2 protected with or without the fix (FR-003). The plants of
  tasks T012 (decrypt skipped, header check skipped, text printed, exit code changed) are red on every platform, each in its named test.
  Each CTest log is kept outside the repository (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4608-<plant>.log). (Reader T1R,
  2026-12-24, after research R171/R172.)

## Assumptions

- The test suite can make a transcript under this account's cipher and one under a stand-in scheme without network.
- The output wording is unchanged; only the counts change (no new shown text, so no owner text gate).
- Nothing is sent to any AI or network and no AI reply text is stored; the restore stays fully offline.
- Dependencies: the archive-open report of MG-2535 (MG-490) and the transcript cipher scheme of MG-491 (`dpapi-user-v1` on Windows,
  include/midigenesis/qt/transcript_cipher.h:41-42), both on main at the copy's commit.
