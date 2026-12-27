# Implementation Plan: Open paid Claude API calls are shown when the studio reopens

**Branch**: `spec/high-4716-4717` (ledger id MG-4716) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4716-mg-4716-open-paid-calls-shown-on-reopen/spec.md`

Code citations are at main b75329331c and were re-read for this plan.

## Summary

Three wiring gaps of MG-3655 close (its FR-009, FR-010 and FR-012):

1. **Reopen notice**: when a song opens (every workspace door and the `.mgproj` open, writable or read-only; Design 2), the studio reads the open
   Claude API call records of that song's project only, through a new Qt-free `openCallsOf(folder, projectId)` beside
   `openCalls` (`src/ai/api_verb_route.cpp:117-138`), and shows them in one message box whose text comes from a Qt-free
   `reopenNoticeText(...)` (owner wording, OD-2). Nothing is sent, booked or written.
2. **Pooling check**: the one product reader that reads studio call records as one set, `studio proof-d record`
   (`src/cli/studio/studio_proof_d.cpp:80-110`), runs `checkArmsNotPooled` (`api_verb_route.cpp:94-108`) before it reads a
   row and refuses `gen.arms_mixed`.
3. **Per-project journal**: `send` books in `claude-api/projects/<key>/budget-journal.jsonl` instead of the shared
   `claude-api/budget-journal.jsonl` (`api_verb_route.cpp:333`). The shared file is kept and only read; the cost limit stays
   studio-wide (OD-1): before each reservation, under one named process lock, the route adds what every other journal holds
   and passes the remaining room as `potCapMicros` (today `o_.capMicros`, `:341`).

## Technical Context

**Language/Version**: C++20 (MSVC 2022 of record; GCC/Clang on Linux, AppleClang on macOS), CMake presets; Qt 6 Widgets
only for the notice box

**Primary Dependencies**: `mg::ai::apiroute` (mg_core, Qt-free: `include/midigenesis/ai/api_verb_route.h`), `BudgetJournal`
(`include/midigenesis/ai/budget_journal.h:88-135`; `JournalTotals` :53-59, `readOut()` :130), `platform::NamedProcessLock`
(`include/midigenesis/core/platform.h:356-366`), studio `StudioAiConnection::ensureVerbApiRoute` area
(`src/gui/ai_connection.cpp:1225-1252`), `MainWindow::afterSongAttached` (`src/gui/mainwindow.cpp:1927-1953`) and `MainWindow::openProject`
(`:1688`); `:2806` is MIDI import and is not hooked (Design 2, research R8)

**Storage**: JSON-lines files under the studio's data folder `claude-api/` (folder rule inline at
`src/gui/ai_connection.cpp:1241-1242`)

**Testing**: `core.api_verb_route` (`tests/core/CMakeLists.txt:2533-2541`, `tests/ai/budget/api_verb_route_check.cpp`, scripted
mock only) for reader, text, journals and limit; `test_api_verb_route` (offscreen Qt test, `tests/gui/test_api_verb_route.cpp`,
registered by the `gui/test_*.cpp` glob in `tests/qt/CMakeLists.txt:619-622`) for the notice at reopen;
`cli.proof_d_record` (`tests/cli/CMakeLists.txt:2920-2923`, `tests/cli/proof_d_record.cmake`) for the pooling refusal

**Target Platform**: Windows x64 (runs of record); Linux x64 and macOS arm64 CI

**Project Type**: desktop app (Qt Widgets studio) over a Qt-free core, plus the `studio` CLI

**Performance Goals**: none set (reviewer 2026-12-25, reversible: the earlier 50 ms goals had no measuring task and were
dropped). Opening reads one project's `calls.jsonl` sequentially; a send reads each journal once under the lock.

**Constraints**: zero sends, bookings and file writes at opening (FR-003); no automatic resend, settle or close (FR-009,
constitution III); reader, text, journals and limit stay in mg_core (constitution II); the shared journal is never deleted,
moved, split, copied or quarantined (FR-007); the limit never covers less than today (FR-008, OD-1); tests use the scripted
mock and the offscreen platform only (FR-010)

**Scale/Scope**: 6 source files (`api_verb_route.h/.cpp`, `budget_journal.h/.cpp`, `ai_connection.cpp`, `mainwindow.cpp`) plus
`studio_proof_d.cpp`; 3 test files

No NEEDS CLARIFICATION remains: the spec's five clarifications and research.md R1-R6 settle every open point.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | MSVC/CMake presets; Linux and macOS keep building (the named lock already has platform seams) | Pass |
| II Offline deterministic core | `openCallsOf`, `reopenNoticeText`, the read-only journal totals and the limit sum live in mg_core with no Qt and no network | Pass |
| III Safe integrations | "reopening a project never contacts a provider by itself", "uncertain requests are never resent automatically": the notice builds no route and touches no provider; no code path added here sends, settles or closes | Pass |
| IV MIDI correctness | No MIDI change | N/A |
| V Proportionate verification | Planted records, scripted mock, offscreen studio, existing CLI test extended | Pass |
| VI Honest claims | Records of different arms are never counted together; mock calls are named as mock | Pass |
| VII Privacy | Notice and records carry model, key label, time and amount only, no request text or key (MG-3655 FR-008) | Pass |
| Studio 2.0 durability | Reservation stays durable before the open line; nothing older is written back at reopen | Pass |

**Post-design re-check (after Phase 1)**: Pass. The design adds one read-only journal replay (no quarantine copy) and one
named process lock; neither adds a dependency, a network path or a Qt link to mg_core.

## Project Structure

### Documentation (this feature)

```text
specs/4716-mg-4716-open-paid-calls-shown-on-reopen/
├── spec.md
├── plan.md              # this file
├── research.md          # Phase 0
├── data-model.md        # Phase 1
├── quickstart.md        # Phase 1
├── contracts/
│   └── reopen-notice-and-journals.md
├── checklists/
│   ├── requirements.md
│   └── money.md
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h     # OpenCall + worstMicros, mock, journal; OpenCallsRead; openCallsOf; reopenNoticeText; journalPathFor
src/ai/api_verb_route.cpp                   # per-project journal, studio-wide limit under a named lock, open line "journal" field
include/midigenesis/ai/budget_journal.h     # readTotalsNoWrite(path): replay without lock, quarantine or create
src/ai/budget_journal.cpp                   # the same replay as open(), with the write steps left out
src/gui/ai_connection.cpp                   # verbApiFolder(): the claude-api folder rule now at :1241-1242, used by route and notice
src/gui/mainwindow.cpp                      # showOpenApiCalls() at the end of afterSongAttached (every workspace door) and after openProject (:1688); status line in a no-question window (Design 2)
src/cli/studio/studio_proof_d.cpp           # checkArmsNotPooled(calls) before the per-row loop (:110)
tests/ai/budget/api_verb_route_check.cpp    # openCallsOf, notice text, per-project journal, shared file unchanged, limit over all journals
tests/gui/test_api_verb_route.cpp           # real send with failNextCloseForTest and a killed child mid-send, reopen offscreen, notice text and groups, New Song and .mgproj doors, no-question window, 0 provider requests, 0 writes
tests/cli/proof_d_record.cmake              # a mixed calls.jsonl refused with gen.arms_mixed
```

**Structure Decision**: all decisions and texts are Qt-free in `mg::ai::apiroute` and `BudgetJournal`; the GUI only finds the
folder and project id, calls them and shows the text; the CLI only calls the existing check.

## Design

1. **Open calls of one song** (FR-001, FR-004, edge cases): `openCallsOf(folder, projectId)` reads only
   `folder/projects/<projectKey(projectId)>/calls.jsonl` with the same pairing as `openCalls` (open minus close by call
   number, `api_verb_route.cpp:117-138`). It returns `OpenCallsRead { calls (oldest first), unreadableLines, folderUnreadable }`.
   Each `OpenCall` gains `worstMicros` (open line `worst_micros`, written at `:375`; -1 when missing or negative, never 0),
   `mock`, `journal`, `group` and `resentAt` (Design 7).
   `readLines` (`:35-46`) skips torn lines silently today; `openCallsOf` uses a counting variant so the notice can say a line
   could not be read. A missing folder or file is not an error and creates nothing. `openCalls` is kept for its tests.
2. **The notice** (FR-001..FR-004, OD-2): `reopenNoticeText(read)` (Qt-free) returns the exact contract text, at most 20 calls (the newest,
   newest first in each group, "and N older ones" per group), the group wording of Design 7 and the unreadable sentences. `MainWindow::showOpenApiCalls()` runs at the
   end of the shared after-open step `afterSongAttached()` (`mainwindow.cpp:1927-1953` at b2732d09d5, MG-4350 "the same for
   every door": `openSongWorkspace` and the New Song ways through `workspaceAttached`, `:166-170`) and after a successful
   `openProject` (`:1688`; File > Open `:953-956`, the library `:2942-2943`) when no workspace is attached. MIDI import
   (`importMidiFile`, `:2793-2806`) opens no song and shows nothing. The key is derived as the verb panel derives it
   (`ai_verb_panel.cpp:628`): the document's workspace service `info().id.str()`, and "studio-song" only when that is empty
   (`api_verb_transport.cpp:41-44`); one helper `verbApiProjectId()` serves both. In a window that asks no questions
   (`!opt_.workspaceRecoveryPrompt`, the rule of `:1960-1963`, for example the smoke test; a normal `--workspace` start asks
   questions, `:218`) it appends the count of calls with no known outcome (Held plus NoKnownOutcome) to the status message
   already shown, never replacing it (kept edits, MG-4667), and opens no box; with 0 such calls it appends the unreadable
   sentence that applies, else nothing. Otherwise it shows one `QMessageBox` (OK) only when the
   text is not empty; offscreen tests read the text through an injectable notice sink like `askApiConsentBox`
   (`api_verb_transport.cpp:46-49`). Read-only openings show it too. No route is built, no settings or keys are read, nothing is written. The count is kept for MG-4666's indicator.
   `verbApiFolder()` takes the folder rule out of `ai_connection.cpp:1241-1242` so route and notice cannot disagree.
3. **Pooling check** (FR-005): `studio proof-d record` calls `checkArmsNotPooled(calls.value())` right after reading
   `calls.jsonl` (`studio_proof_d.cpp:80`) and fails with its code and message before any row, so an API record in the Claude
   Code file is refused as `gen.arms_mixed` naming both arms instead of today's schema refusal `studio.parse.proofd` (`:110`).
   The other readers are reviewed in research.md R2 and R8 (`src/` and `tools/`): none pools. The check is a guard: Proof D
   reads only the Claude Code folder, so the mixed case arises from a planted or copied API line (FR-005).
4. **Per-project journal and studio-wide limit** (FR-006..FR-008, OD-1): `send` opens
   `projectDir(projectId)/budget-journal.jsonl` with the same wide header (`:328-333`). Before `reserveAndDispatch`, it holds a
   `platform::NamedProcessLock` named from the folder (`"mg-claude-api-limit-" + sha256(folder)[0..16]`; no lock file in the
   folder), sums `settled + held + reserved` of the shared journal and of every other `projects/*/budget-journal.jsonl` with
   `readTotalsNoWrite`, and passes `max(0, cap - others)` as `potCapMicros`. The project journal's own totals are applied by the
   journal itself, so the sum covers every journal once. The lock is an `std::optional` released right after
   `reserveAndDispatch` writes the reservation, before the provider send (J4716b N2); a test seam `afterLimitSumForTest` runs
   between the sum and the reservation (plant P3), and a scripted provider checks the lock is free during the send (P5). A journal that
   cannot be read refuses the send (`route.api.limit_unreadable`, nothing sent), the safe side.
5. **Shared journal kept** (FR-007): it is only read, with `readTotalsNoWrite` (no lock line, no quarantine copy, no create).
   The open line records `"journal": "project"`; old lines have no field and mean the shared journal. `journalPathFor(folder,
   openLine)` gives MG-4666's settling door the one journal that holds a reservation, so settling an old held reservation is
   written to the shared journal and nowhere else. This feature adds no settling call (FR-009).
6. **Never resend** (FR-009): the resend door of MG-1364 is unchanged; the notice has no Retry button.
7. **States of an open line** (FR-002, FR-004, J4716 B3 and H5): `send` settles (`api_verb_route.cpp:467`) before it appends
   the close line (`:489`) and ignores a failed close, so an open line may stand behind a settled reservation. `openCallsOf`
   therefore (a) marks `resentAt` from a later `resend` line whose `resend_of` names the call (`:344-357`), and (b) for each
   open line finds its journal with `journalPathFor`, reads its bytes once (no lock, no write) and takes the state of the
   line's `reservation` from `journalRequestDetails` (`budget_journal.h:155-191`; `readTotalsNoWrite` has no per-reservation
   state, J4716b N1). Groups (third revision, ruling 329): Held (reserved, dispatched), NoKnownOutcome (uncertain: a cancel, an answer
   with no known cost, HTTP 500; the money stays held, `budget_journal.h:124`), Booked (charged), NoCharge (rate limited, spend
   refused, not sent), NotInRecord (reservation in no journal, or the journal file known not to exist: possibly charged, not
   counted), RecordUnreadable (the journal can't be read, its existence check failing included: "The spending record (<file>) can't be
   read. No request is sent through the Claude API from the AI verbs until it can"). Held and NoKnownOutcome show the amount and "still counts"; "They may have been charged" only when a call of the group
   is not a mock; a resent call keeps its group and adds "sent again by you <time>" only when the new call's open line exists
   (H5, G-code 2). One title, "Claude API requests whose record wasn't closed". Fourth revision (ruling 377,
   RECHECK 2): `reopenNoticeText(read)` takes no window flag; the held group says "These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, they may still be running in this or another window, or their end couldn't be saved. (RECHECK c 5)" in every window. NotInRecord
   says "The spending record has no entry of their own for them, so their cost may not count against your cost limit." (RECHECK c 2:
   true with and without MG-4833's new record). RECHECK c: an entry belongs to a call only when it names that call's request
   (a block's entry, not "api-call-N", by its id alone); EntryDamaged is a reservation not found beside a damaged journal line;
   RecordUnreadable names the journal file and stops only the AI verbs' Claude API sends; calls.jsonl gone with a damaged or
   unreadable journal is named and refused (route.api.record_missing); the 20 listed calls are the newest, newest first in each
   group, and every group with calls keeps its sentence and says "and N older ones". FR-011 (T065, RECHECK f): requests the
   song's own journal holds as reserved, dispatched or uncertain under "api-call-N" that no open line lists are counted in the
   notice and the status-line number and keep their numbers in `nextCallNumber`; an unknown `journal` value is EntryDamaged. A missing calls.jsonl beside a spending record is MG-4776's (ruling 367), and so are the call number
   taken under the limit lock and the record lines a cut-off line can't swallow: MG-4716 joins only together with MG-4776. `BudgetJournal::readTotalsNoWrite` and the limit sum use the error-code
   form of `exists`: an error is `journal.unreadable`, never zero (G-code 3, FR-008, `budget_journal.cpp:793`). Nothing writes a close line
   here and nothing records a late answer (FR-004, FR-009).
8. **Existing tests** (J4716 H9): the cases of `tests/ai/budget/api_verb_route_check.cpp` that open the shared
   `d / "budget-journal.jsonl"` (`:138`, `:165`, `:273` at b2732d09d5) move to the project journal; none keeps writing to the
   shared one.
9. **Factory and older binaries** (decision 201, H11): no factory caller of the route exists (research R8); any later one
   shares the studio-wide limit. An older studio binary running at the same time books in the shared journal without the limit
   lock: accepted and named in the spec, not prevented.

## Background facts with code places (moved from spec.md in its seventh revision, 2026-12-26; facts at main b75329331c)

- The Claude API verb route (MG-3655) writes an `open` line to `claude-api/projects/<project key>/calls.jsonl` before each
  send and a `close` line after it (`src/ai/api_verb_route.cpp:359-377` open line, `:471` close line, schema `mg.studio_api_call/1`,
  `include/midigenesis/ai/api_verb_route.h:28`). A crash between the two leaves an open line: a paid request whose outcome
  is unknown and whose reservation stays held (MG-3655 FR-007).
- `openCalls(folder)` (`src/ai/api_verb_route.cpp:117-138`, declared `include/midigenesis/ai/api_verb_route.h:80-90`) lists
  those open lines, but only tests call it (`tests/ai/budget/api_verb_route_check.cpp:171, 297, 307, 367`;
  `tests/gui/test_api_verb_route.cpp:204`). The studio builds the route only when a verb is used
  (`src/gui/ai_connection.cpp:1225-1252`), and the song-open path recovers only the studio's own provider ledger
  (`src/gui/document.cpp:1625-1634`, MG-833), not `claude-api/`. So the person is never told, which breaks MG-3655 FR-009
  ("Opening a record folder MUST report every open record without a closing line as uncertain",
  `specs/3655-mg-3655-factory-api-route/spec.md:180-181`).
- `checkArmsNotPooled` (`src/ai/api_verb_route.cpp:94-108`) refuses records of different arms (`gen.arms_mixed`), but only
  tests call it (`tests/ai/budget/api_verb_route_check.cpp:513-516`), against MG-3655 FR-010 (`spec.md:182-183`).
- The budget journal is one file for every project, `claude-api/budget-journal.jsonl` (`src/ai/api_verb_route.cpp:333`),
  against MG-3655 FR-012 ("per project", `spec.md:186-187`). The cost limit is applied against that shared journal
  (`:340`, `reserveAndDispatch(kPot, worst, stamp, o_.capMicros, id)`), so today the limit is studio-wide.
- The AI panel sends with the project id of its song's workspace service (`src/gui/ai_verb_panel.cpp:628`, `song_` always
  set); only when that id is empty does the transport use the key "studio-song" (`src/gui/api_verb_transport.cpp:41-44`). That
  song is the document's, except in the new-song window, whose song lives only in memory under its own new id
  (`src/gui/ai_new_song_window.cpp:42`); once the studio stops, no opening reads that id again (sixth revision, ruling 450).
- `send` settles the journal (`src/ai/api_verb_route.cpp:467` at b2732d09d5) before it appends the close line (`:489`), and a
  failed close append is ignored, so an open line can stand behind a reservation that is already settled. A person's resend
  through MG-1364 writes a `resend` line naming the original call but never closes the original open line. A cancel and
  failures mapped to `Uncertain` (for example HTTP 500) are closed with the reservation still held.
- Only the studio GUI builds the route (`src/gui/ai_connection.cpp`); no factory caller of the route exists in `src/`, `tools/`
  or `include/` (J4716 re-check, 2026-12-25). `tools/` (mg_evidence) has no reader of `calls.jsonl`.
- The earlier-sends list of MG-4303 (`src/workspace/private_present.cpp:155-180`) reads the studio audit and the Claude Code
  calls but not the API route's calls (noted for the lead; see Assumptions).

## Complexity Tracking

| Addition | Why needed | Simpler alternative rejected because |
|----------|------------|--------------------------------------|
| Named process lock around the limit sum and the reservation | the studio-wide limit reads several journals before one reservation | without it two studio windows could each pass the limit with the same room |
| `readTotalsNoWrite` beside `BudgetJournal::open` | `open` quarantines corrupt lines into `<path>.quarantine`, a write and a copy of the shared journal | opening the shared journal normally would break FR-007 and the zero-write reopen |
