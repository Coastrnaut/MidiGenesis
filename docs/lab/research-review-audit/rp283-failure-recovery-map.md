# RP-283: failure, cancel and recovery paths a person can meet

Research map, 2026-12-22. Read from `origin/main` at `e6a6f24ae13c48c12a3a618b4745fcf4bc806e1b`. Nothing was built or run, so
every statement about behaviour comes from reading the code and the tests. The full table is
[rp283-failure-recovery-map.tsv](rp283-failure-recovery-map.tsv), one row per path.

## Result

| Surface | Covered | Weak | None | Paths |
| --- | --- | --- | --- | --- |
| Studio | 29 | 6 | 9 | 44 |
| Command line | 14 | 2 | 1 | 17 |
| Tool servers | 5 | 1 | 2 | 8 |
| All | 48 | 9 | 12 | 69 |

- **Covered**: a test drives the path and checks what the person is left with. `evidence_read` says whether the whole test
  (`read`) or only the cited part (`partly read`) was read.
- **Weak**: a test exists, but it stops at the library, skips the case, or checks less than the path needs.
- **None**: no test was found by searching the tests by name and by the functions involved. A search can miss a test.
- "Not checked line by line" in `guide_agrees` means the guide has a section on the subject, but its sentences were not
  compared with the test.

RP-283 is not met: 21 paths are weak or untested, and the guide disagrees with the product in several places.

## Relation to the existing table

`tests/docs/failure_paths/failure-paths.tsv` (MG-3532) lists 33 paths and marks all of them covered. Its check,
`docs.failure_paths`, proves that each named test is registered and each guide heading exists. It does not prove that the test
drives the path. Row T-05 shows the difference (TS-01 below). The table has no row for the song factory, the second recovery
journal, a failing journal write, stored provider pauses, budget renewal or the library database.

## Gaps, most serious first

### 1. The classic recovery journal can lose work (ST-08, ST-09, ST-10, ST-12)

This affects classic `.mgproj` projects only. Song folders, the default, do not use this journal. All four are found by
reading and have not been reproduced.

- **Work after a torn record is never read back.** `RecoveryJournal::append` adds to the end of the file
  (`src/core/project.cpp:274`). `recoverLatest` stops at the first damaged record (`:295-297`). `StudioDocument::recover`
  keeps the same file (`src/gui/document.cpp:584-589`). After restoring from a torn journal, every later snapshot is
  written behind the damage, so a second crash restores the first snapshot again. The existing test does not append after
  the damage.
- **A fully damaged journal is silent.** `hasRecovery` is false (`document.cpp:582`), so the person is told nothing, and the
  new session writes behind the damage.
- **A second journal is never offered.** After **No**, the window saves to `recovery-2.mgj` (`document.cpp:598-613`). Each start
  looks only at `recovery.mgj` (`src/gui/mainwindow.cpp:135,411`). If that window crashes, its work stays on disk but no start
  offers it. The test checks a clean close only.
- **A failing journal write is silent.** The timer ignores the returned status (`mainwindow.cpp:744`).

### 2. The studio calls a live factory cell uncertain and advises a rerun (FA-01)

The Run page and the Ask view call `cellStates(run)` without saying that a runner is live (`src/gui/factory_run_page.cpp:505`,
`src/gui/factory_ask_view.cpp:265,286`). A cell that is being sent is then shown as uncertain, with the advice to rerun it.
MG-3772 corrected this for the command line only. No studio test plants such a cell.

### 3. The studio resends an uncertain factory cell without asking (FA-02, FA-03, FA-04, FA-09)

The troubleshooting guide says an uncertain request is retried only after the person confirms the possible duplicate charge.
`rerunSelected` starts the send at once (`factory_run_page.cpp:386-428`). This is the case Music reported on 2026-12-22: a
cell left uncertain when the application restarted. The runner itself is safe: it does not resend by itself, and that is
tested. Closing the studio during a run has a question but no test, and the user guides do not mention uncertain cells.

### 4. The guide promises choices that no screen offers (PR-05, PR-06, PR-07)

`ai-composer.md` describes a resume overview, four choices for a stored provider pause, and renewing a used-up budget. In
`src/`, the overview is called only by the hand-off code, only "continue offline" resolves a stored pause, and
`renewSession` has no caller. The studio shows a count of waiting requests. The library rules are tested.
The question about a lost answer (PR-03) does exist in the studio, but no test answers it.

### 5. The tool server ignores cancel, and the table says it is covered (TS-01)

`src/mcp` has no cancel handling. `test_mcp_server` checks only that the cancel notice gets no reply. A call ends at its time
limit instead, which is tested. The guide does not say this.

### Smaller gaps

- Ctrl+C has no handler in the command line programs and no description (CL-11). The campaign resume test uses a planned stop
  after two jobs, not a kill (CL-12).
- The song workspace server's refusal when the song is open elsewhere has no test of its own (TS-08).
- Losing unsaved candidates when a tool server ends is documented but not tested (TS-06).
- The library tab disappears without a message (ST-26, MG-2971 pending). The read-only export folder is not run on Windows
  (ST-23, MG-3505 pending).
- A real power cut is not tested, and the guide says so (ST-06).

## Guide sentences that need a correction

| Where | Problem |
| --- | --- |
| `docs/guides/professional.md:195` | Says **No** discards the journal. The product, its test and `troubleshooting.md` keep it. |
| `docs/guides/ai-composer.md:420-441, 1246-1255, 1295-1307` | Describes controls that were not found (gap 4). |
| `docs/guides/ai-composer.md:836-884` and `1246` | One part allows up to two repeats after a rate limit; the other says nothing is retried automatically. The table at 912-936 explains it, but a reader meets the conflict first. |
| `docs/guides/professional.md` | Does not describe the question asked when the last save fails while closing (ST-02). |
| `tests/docs/user_flows/user-flows.tsv`, row W7-57 | Still open, although MG-1672 has passed and has a test. |
| `tests/docs/failure_paths/failure-paths.tsv`, row T-05 | Marked covered; should be open. |

## Proposed engineering tasks

No ids are allocated here. "Nearest" is the closest entry in `docs/lab/engineering/backlog/plan.md`; states come from
the ledger on the same commit.

| Task | Change | Acceptance test (fails today unless noted) | Nearest id |
| --- | --- | --- | --- |
| T1 | Before writing to a journal with a damaged record, start a clean one and keep the damaged file aside; say so when nothing can be restored. | Write a good record, a torn one, restore, save a third state, crash: the third state is offered. With only damaged records, the window names the kept file. | none |
| T2 | Offer every kept journal at the start, newest first. | Answer No, edit, autosave, crash, start: the content of `recovery-2.mgj` is offered, and the first journal is unchanged. | none (MG-1632 passed) |
| T3 | Correct the sentence about **No** in `professional.md`. | A docs check finds one description of No, matching `test_recovery_journal_kept`. | none |
| T4 | Show a failed classic autosave in the save status. | Point the journal at a path that cannot be written: the status says it is not saved, and clears after a good write. | MG-2902 (pending); add this case |
| T5 | Show live factory cells as sending in the studio, and ask about a possible duplicate charge before rerunning an uncertain one, in both the studio and the command line. | With a live runner, the page says sending and rerun is off. With a dead one, rerun sends nothing until the person confirms, then sends once. | none (MG-3772 passed, command line only) |
| T6 | Test the lost-answer question. | Plant one unknown turn: Cancel sends nothing, Abandon sends nothing more, Retry sends once. May pass today. | MG-2788 (pending) |
| T7 | Either add the overview, the three missing pause choices and budget renewal to the studio, or remove them from the guide. | Reopen a song with one unknown request, one pause and one used-up budget: each is listed, and each choice works from the keyboard with no send before it. | MG-2788 and MG-3864 (pending) cover parts |
| T8 | Test closing and killing the studio during a factory run. | Close and No: the run goes on. Close and Yes: no new cell starts and the window closes after the current one. Kill and reopen: the cell is uncertain and nothing is sent. The close part may pass today. | none (MG-3661, MG-3675 passed) |
| T9 | Test the song workspace server on a song that is open elsewhere. | With a grant: exit 7, the message names the holder, nothing is written. Without a grant: reads work. May pass today. | none |
| T10 | Describe Ctrl+C and test a killed campaign. | Kill a campaign during its second job and resume: the finished job is not repeated and no partial file is used. | none |
| T11 | Say in the tool server guide that a cancel notice does not stop a call and that unsaved candidates end with the server; set row T-05 to open. | A test sends a cancel notice during a slow call and checks the documented result; another restarts the server and gets a named refusal for an old session. | none |
| T12 | Describe the close question, and join the two passages on repeats after a rate limit. | A docs check finds each of the four buttons named in the guide. | none |
| T13 | Update row W7-57. | `docs.user_flows` passes with the row covered by `test_new_song_unsaved`. | MG-1672 (passed) |

## Not checked

- No program, test or build was run, so gap 1 and gaps 2 to 4 still need a reproduction by engineering.
- Whether the named tests passed on this commit.
- Many guide passages were located but not compared sentence by sentence; the table marks each one.
- Paths on Linux and macOS, installers, and rendering or audio device failures.
- Whether every kind of failure is in the table. The list was built from the guides, the existing tables, the error codes and
  the test names.

## Checked again on 24 December 2026

Read from integ/rolling `8d6b3e0d23` (gate 3, now on main), by reading code and tests only; nothing was built or run. The
21 paths that were weak or untested on 22 December now stand at 4 covered, 10 weak and 7 without a test (one of these, ST-06,
needs no task because the guide states the limit). The four covered are the ones fixed on 23 December: ST-08 and ST-12
(MG-3913, `tests/unit/test_project.cpp:112`, `tests/gui/test_autosave_failure_notice.cpp:39`) and FA-01 and FA-02 (MG-3914,
`tests/gui/test_factory_panel.cpp:658-738`, `tests/gui/test_factory_ask.cpp:574`). One path moved since then: TS-08 went from no
test to weak, because MG-4036's `ws_mcp_send_rights_live` holds the song open while the read-only server runs; refusing with
exit 7 under a grant is still untested. The guide sentence about **No** is now correct (`docs/guides/professional.md:242`), and
row T-05 of `failure-paths.tsv` now says open. The ids that would close the rest (MG-4355, 4408, 4409, 3505, 2971) are all
pending and have no spec folder on this revision; the guide promises of PR-05 to PR-07 are nearest to MG-4517. Still without a
test and touching lost work, storing or sending: ST-09 and ST-10 (recovery files never offered, MG-4355), FA-03 (closing the
studio during a paid batch, MG-4408), CL-11 (Ctrl+C), TS-06 (unsaved candidates end with the server) and ST-26 (library
silently hidden, MG-2971). FA-09 (the command line resends a possibly paid song without asking, MG-4409) and PR-03 (the
lost-answer question, MG-4408) are weak and touch sending and spending. RP-283 stays open. Work table:
`C:/GIT/MidiGenesis-tmp/research-r/R180/recheck.tsv`.
