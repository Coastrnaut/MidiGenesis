# Implementation Plan: Two programs never lose a line in a shared log

**Branch**: `feat/mg-4774-4777-shared-logs` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4774-mg-4774-shared-log-append/spec.md`

## Summary

The Windows append opens the file for appending only, so the system places every write at the current end. A small shared step in the core (`appendRecordLine`) takes the lock of a log, checks
the last byte, runs the caller's check and appends. It is taken out of the AI call log, which then uses it too. Six writers without a lock move to it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `mg_core` with the platform seam (`appendDurable`, `NamedProcessLock`); no Qt in the shared step

**Storage**: JSON Lines files; formats unchanged

**Testing**: CTest `core.shared_log` (new; starts copies of itself as other programs), `ai.call_identity`, `core.budget_journal_faults`, the send rights, revision store and Claude Code route tests

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: desktop app and command line

**Performance Goals**: a plain append within 20% of today's time; the cost of the shared step is measured (SC-004)

**Constraints**: offline; normal lines byte-identical; no repair of an existing file; tests write only in their own folder

**Scale/Scope**: about 100 lines of new core code, 6 callers

## Constitution Check

- I Native toolchains: the Windows change is inside the platform seam. Pass.
- II Local-first, Qt-free core: standard library and seam only. No connection. Pass.
- III Modular; uncertain requests never resent: a failed confirmation still stops the send; nothing is resent. Pass.
- IV MIDI: not touched. Pass.
- V Verification: each requirement has a test; today's code is planted and must go red. Pass.
- VI, VII: no quality claim; logs hold no new content. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-002** `src/platform/platform_windows.cpp` `appendFileDurably`: `CreateFileW` with `FILE_APPEND_DATA | SYNCHRONIZE` instead of `GENERIC_WRITE`; the seek goes away. Write-through, sharing, codes
  and fault switches stay. The POSIX side already opens with `O_APPEND`.
- **FR-003 to FR-006** `include/midigenesis/core/record_append.h`, `src/core/record_append.cpp`: `appendRecordLine(file, line or check, options)`. Order: lock (try every 5 ms, at most 10 s; `kWindowRecordWait`, 2 s, for the four confirmations and two outcomes of the window), check, last byte, append,
  size, unlock. The check is a function that returns the line, an error, or an empty text for "nothing to write".
- **FR-007** callers: `src/ai/consent/send_rights.cpp` (both), `src/gui/api_verb_transport.cpp` (outcomes), `src/gui/cli_verb_transport.cpp` (outcomes), `src/qt/cli_studio_route.cpp` (calls, refusals and the usage log; the log of usage starts keeps `appendLine`),
  `src/workspace/revision_store.cpp` (journal, corrections).
- **FR-008** `src/ai/provider/call_identity.cpp`: `append` and `appendNext` call the shared step with the log's own lock name; `waitFor` and the fresh-line code there go away. The remembered next number belongs to the size
  that the shared step returns, taken while the lock is held.
- **FR-009, FR-010** the line is built by the same code. The shared step only ever adds bytes: a line end before the new line when the last one has none.
- **FR-011** `recordCorrection` reads the held correction inside the check.
- **FR-014** `src/workspace/private_present.cpp` `earlierSends` counts the damaged lines (`EarlierSends::damagedLines`) and `privateMarkNotice` says so; `src/cli/studio/studio_proof_d.cpp` names file and line in the table, in `damaged_lines` of the record and in the warning `proofd.damaged_lines`; the outcome is then `mismatch`, never `ok`.
- **FR-012** unchanged code path in `send_rights.cpp`: any error becomes `kRecordFailedCode`.

## Project Structure

### Documentation (this feature)

```text
specs/4774-mg-4774-shared-log-append/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/record-append.md
└── checklists/requirements.md, shared-log.md
```

### Source Code (repository root)

```text
include/midigenesis/core/record_append.h, src/core/record_append.cpp   new
src/platform/platform_windows.cpp, include/midigenesis/core/platform.h  append access, comment
src/ai/provider/call_identity.cpp, src/ai/consent/send_rights.cpp, src/workspace/revision_store.cpp
src/gui/api_verb_transport.cpp, src/gui/cli_verb_transport.cpp, src/qt/cli_studio_route.cpp
src/gui/composer_session.cpp, src/gui/context_action_dialog.cpp         the 2 s wait of the confirmation
tests/ai/send_rights_check.cpp, tests/gui/test_send_rights.cpp         a confirmation while another program uses the record
tests/core_standalone/shared_log_check.cpp                             new, registered in tests/core/CMakeLists.txt
tests/workspace/experiment/revision_store_check.cpp                    half line, two corrections
```

**Structure Decision**: the shared step is a core file of its own, not part of the platform seam, because it needs the hash for the lock name and no system call.

## Plants

Patches in `C:/GIT/MidiGenesis-tmp/w-4774/plants/`, each applied once to a build and taken back:

- P1: `GENERIC_WRITE` and the seek (today's append). `race_plain` goes red.
- P2: no fresh line in the shared step (today's consent append). `half_line` goes red.
- P3: the check runs before the lock (today's correction). `race_check` goes red.
- P4: `appendJournal` calls `appendDurable` (today). The half-line case of `revision_store_check recovery` goes red.

- P5: a whole last line without its line end isn't counted. The case `half_line` and the corrections of `revision_store_check` go red.
- P6: the call and refusal records and the usage log use the old append. `usageLogAfterACutOffLine` of `test_claude_cli_usage_reader` and the half-line cases of `test_claude_cli_studio_route` go red.
- P7: the readers refuse the whole call record for one damaged line. `test_private_marks_panel` and `cli.proof_d_record` go red.
- P8: the window waits 10 s for a confirmation. `test_send_rights` (`recordInUseSendsNothing`) goes red.

P1 also turns `api_calls` red by chance only; it depends on timing.

## Complexity Tracking

No violations.
