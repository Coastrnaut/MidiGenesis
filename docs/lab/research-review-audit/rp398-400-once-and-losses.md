# RP-398 and RP-400: edits applied once, exports that report losses

## Plan (written before any fixture was run, 2026-12-23 05:33 EST)

Programs: the finished build of commit `5a4c65af3e` (`midigenesis_ws.exe`, `midigenesis.exe`), read only. Offline. No provider.
The notes of a version are read back from its MIDI export by a small reader of my own, not by the program that is tested.

The ledger lists the fixtures in one line each. Some need the studio window or a model. The table says what is run instead.

### RP-398

| Id | Ledger text | What is run | Passes when | Planted fault that the check must report |
|---|---|---|---|---|
| A1 | a retried edit shows one applied version | `studio edit apply` (add one note, move one note), sent twice with the same base | one new version; the notes moved once; the second send is refused with a reason | the second send uses the new base, so the edit is stored twice |
| A2 | preview, change by hand, apply | two different edits on the same base | the second is refused, the first stays, the text names the conflict | the first edit's note is taken out of the expected notes |
| A3 | drop the connection, reopen | the process is stopped at many different moments during one edit; then the folder is read and the edit is sent again on the old base | the edit is there 0 times or once, never in part; after the second send exactly once | a folder where the edit was stored twice |
| A4 | refused edit, then a valid waiting one (MG-3934) | a script of two requests: an edit in a locked section, then a valid edit; the window itself cannot be run here, so its code is read on `main` | the valid edit is stored; the refusal names the lock | the valid edit is left out of the script |
| A5 | overlapping edits; both or a conflict | two branches change the same note, then two different notes; merge | same note: named conflict and nothing stored; different notes: both stored | one branch's edit is taken out before the merge |
| A6 | two processes at once | two edits on the same base started together | one is stored, the other refused | as A1 |

Not run here: a candidate search that is interrupted (needs a model or the studio) and the combined check of a cadence.

### RP-400

One song written by hand with one of each: key change, tempo change, metre change, pitch bend, controller, programme change, lock,
section name, comment, lyric or text, tied note over a bar line, very short note. It goes out to MIDI, MGL, project file, archive and
MusicXML and comes back. For each item: is it still there, and if not, is the loss named in the report or in the text that a person sees?

Planted fault: the exported file is changed by hand (one key change, one bend and one note removed). The check must report each.

Versions: which ids does a stored version keep (song, version, program, model)?

A check whose planted fault is not reported counts as no result.

