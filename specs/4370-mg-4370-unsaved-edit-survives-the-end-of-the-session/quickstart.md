# Quickstart: MG-4370

Prerequisites: a Release build with the targets `mg_core_tests` and `mg_studio_tests`.

```powershell
ctest --preset agent-ninja-release -R "mg4370|workspace_shutdown|workspace_autosave|mg4265|mg4350|test_studio_shutdown|test_studio_recovery" -j 8
```

| Test | Shows |
|---|---|
| `core.mg4370_kept_edits` | the file (write, read, damaged, other song, remove) and the close rule of [the contract](contracts/kept-edits.md) |
| `backlog.mg4370.ac01_refused_edit_kept` | AC-1: Windows' signal with a refused edit |
| `backlog.mg4370.ac01_waiting_edit_kept` | AC-1: an edit that waits for its first save |
| `backlog.mg4370.ac01_failed_save_kept` | AC-1: a failed save; the close isn't normal |
| `backlog.mg4370.ac01_crash_kept` | AC-1: no close at all; three edits |
| `backlog.mg4370.ac02_offer_every_door` | AC-2: program start and start screen, "Keep for later" |
| `backlog.mg4370.ac02_newer_version_untouched` | AC-2: put back goes to a new branch |
| `backlog.mg4370.ac02_choices` | AC-2: file, discard with and without the confirmation, read-only |
| `backlog.mg4370.ac03_normal_close` | AC-3: nothing kept, nothing asked; removed after a save, Undo and "Close anyway" |

By hand: open a song in the studio, make its database refuse a write (another program holds it), edit, wait two seconds, end the program in the
Task Manager, open the song again: the offer names the edit.

## Planted faults

Patch files in `C:/GIT/MidiGenesis-tmp/spec-handover/`, each applied alone on the finished branch:

| Patch | Fault | Must fail | Rule |
|---|---|---|---|
| `planted-4370-normal-and-nothing-kept.patch` | nothing is kept at the session's end and the close is normal | `core.mg4370_kept_edits`, `ac01_waiting_edit_kept` | FR-002, FR-005 |
| `planted-4370-failed-close-normal.patch` | the close after a failed save is normal because the edit is kept | `core.mg4370_kept_edits` | FR-005 |
| `planted-4370-no-write-while-working.patch` | written only at the session's end | `ac01_crash_kept`, and the slots that begin with a crash (`ac02_*`, `ac03_normal_close`) | FR-001 |
| `planted-4370-asks-after-the-signal.patch` | the closing window asks after Windows' signal | `ac01_waiting_edit_kept`, `ac01_failed_save_kept` | FR-002 |
| `planted-4370-offer-only-at-start.patch` | the offer only for the program's start | `ac02_offer_every_door`, `ac02_choices` (it uses the start screen's door) | FR-006 |
| `planted-4370-over-newer-version.patch` | put back on top of the newest version | `ac02_newer_version_untouched`, `ac01_refused_edit_kept`, `ac01_waiting_edit_kept` | FR-009 |
| `planted-4370-discard-unasked.patch` | Discard deletes without asking | `ac02_choices` | FR-008 |
| `planted-4370-file-stays.patch` | the file stays after the edits were saved or taken out | `ac03_normal_close` | FR-010 |
