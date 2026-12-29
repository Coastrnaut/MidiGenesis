# Implementation Plan: A recording that waits survives a crash (MG-5280)

**Branch**: `platform/macos-arm64` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

No code before the owner has answered D1 to D3 and MG-4496 is on this branch. This plan follows the proposed answers; the last section says what another answer changes.

## Summary

When a recording begins to wait, the recorder writes it into one small file in the local application data folder and flushes it to the disk. Only then does it tell the window, which shows the review. The file goes with Discard, or once the song that has the notes is safe. Opening a song for writing looks for files of that song that no running window holds, and gives the first one back to the recorder as a waiting recording.

## Technical Context

**Language/Version**: C++20; Qt 6 only in `src/gui`

**Primary Dependencies**: none new

**Storage**: `<local application data folder>/waiting-recordings/<id>.json` (`studioAppLocalDataFolder()`, as for `recovery.mgj`); [data-model.md](data-model.md)

**Testing**: one core check (no Qt) and one studio test (offscreen), a program that is ended by force; all through CTest

**Target Platform**: Windows (of record), Linux, macOS

**Project Type**: desktop application with a core library

**Performance Goals**: 10,000 notes stored in less than 0.2 s (SC-004)

**Constraints**: nothing is written while a recording runs (D3); no question at the end of the session; the core stays free of Qt; nothing is sent

**Scale/Scope**: one new core file pair, one new dialog, changes in about 5 files, 3 guide pages

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Files and locks through the platform seam (`writeTextAtomic`, `NamedProcessLock`); no platform macro |
| II Offline, deterministic core | the file code is in mg_core without Qt; no music is generated |
| III Safe integrations | no provider is touched |
| IV Verified MIDI | the notes come back exactly; Keep stays the one way into the song, with its locks |
| V Honest verification | tests first, red on the present program; planted faults only after the owner's yes |
| VI No unsupported claims | the limits stand in the spec and, after the owner's yes, in the guide |
| VII Privacy | **open**: unreviewed playing is written to the disk. D1, D2 and the guide's sentence wait for the lead and the owner |
| Studio 2.0: one transaction path | the stored recording is no second master of the song; it is only offered |

One gate is open on purpose (VII). It stops the code, not the plan.

## Project Structure

```text
include/midigenesis/workspace/waiting_take.h    new: WaitingTake, write, read, change the state, remove, clean up
src/workspace/waiting_take.cpp                  new
src/platform or src/core                        new: the helper that says whose file it is, also used by MG-4496
src/gui/midi_recorder.{h,cpp}                   stores before stateChanged; takes one back; removes
src/gui/document.{h,cpp}                        tells when the song shown is safe on the disk or given up; its place, title and number; the random mark in the recovery file
src/gui/mainwindow.{h,cpp}                      after offerKeptEdits(): the review; the end of the session; the list's action
src/gui/take_review_dialog.{h,cpp}                     the line on top (contracts/words.md)
src/gui/waiting_takes_dialog.{h,cpp}            new: the list (User Story 5)
tests/core_standalone/mg5280_waiting_take_check.cpp   new
tests/gui/test_waiting_take.cpp                 new
docs/guides/                                    professional.md, troubleshooting.md; privacy-security.md only after the owner's yes
```

## Design

1. **Order.** `stop()` stores and then sends `stateChanged()`. If storing fails, it still sends it and the review names the reason (FR-010). Every way that stops a recording goes through `stop()`: the button, a lost input, another song (MG-4499), closing, and the end of the session.
2. **The end of the session.** `commitDataRequest` stops a running recording first. A recording that waits is stored already. The 250 ms debounce of kept edits isn't used here.
3. **Coming back.** After `offerKeptEdits()` in a song folder, after a song file has been opened, and after the recovery file was restored. The recorder gets the notes, the track and the tempo map as if it had just stopped, so Keep, Discard, "Use the armed track", MG-4461 and MG-4499 work unchanged. One recording waits at a time: the next comes after a decision, also when one for another song waits already.
4. **Whose file.** One helper for this feature and MG-4496: a list inside the process and a named lock per file, because on Windows the same thread gets the same lock twice. The helper keeps the lock from the look until the decision; MG-4496 gives it back in between, and that isn't copied. Rule: it is taken on the window's thread, never on a pool thread (MG-5306). When the lock can't be made, the recording is only listed.
5. **Three states.** `waits`, `kept`, `done`, see data-model.md. Keep writes `kept` before it changes the song. The document tells when a version was stored or a file saved; the autosave doesn't count.
6. **The song and the track are noted early.** The recorder's `Origin` gets the number, the place, the title, the recovery file's random mark and the track's check number at the start and at each change of the same song, where MG-4499 renews the tempo map. `stop()` uses only these, because `onOtherSong()` runs when the document already holds the new song.
7. **The review window** is not opened while `sessionEnds_` holds. `askAboutRecordedTake` asks nothing then either: the window may close, and the copy just waits. macOS is the one exception named in the spec.
8. **Only this account.** The folder is made for the owner only where the system has such rights; on Windows the data folder's own rights hold. It is the local one, so a roaming profile doesn't carry it to a server.
9. **The mark in the recovery file.** `RecoveryJournal::append` (`src/core/project.cpp`) writes the whole song as one JSON record. The mark goes beside the song in that record and never into the song itself, so no saved file or export has it. Before that is built, T002 checks that a studio without this feature still restores such a record. A recovery file without it is restored as today; its recordings are only listed.

## If D1 to D3 are answered otherwise

| Answer | Change |
|---|---|
| D1 B, encrypted | The content goes through the store that protects transcripts. Needs a look at macOS and Linux, where it can ask the person. About a day more |
| D1 C, in the song's folder | FR-002, FR-008, SC-005 and the privacy row change; songs in one file need another place anyway |
| D1 D, after a yes | A setting and a sentence in the review window; User Stories 1 and 2 hold only with it |
| D2, after a time | A date check at the start; a text that says what was deleted |
| D2, no list | User Story 5, FR-012 and the dialog go; songs never saved need another way back |
| D3, while it runs | A new feature: writing beside the input, its own limits for delay |
