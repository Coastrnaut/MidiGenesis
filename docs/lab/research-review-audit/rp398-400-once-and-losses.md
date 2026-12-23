# RP-398 and RP-400: edits applied once, exports that report losses

Run on 2026-12-23, 05:32 to 05:50 EST, with the finished build of `5a4c65af3e`. Offline. The only model was the program's own mock.
"Ran" means that I ran it on that build. "Read" means that I read the code on `main`.

## Answer

- **RP-398, command line: yes, exactly once.** No edit was stored twice or in part, and none was refused without a word
  (ran: 80 stopped edits, 20 pairs started together, repeated edits, merges, an accepted proposal). One gap: an older MIDI file that is
  taken in again undoes a later edit and does not say so.
- **RP-398, studio window: no.** A refused edit still takes later valid edits with it (read; MG-3934, open).
- **RP-400: no.** Project file and archive keep everything. MGL names nearly all losses. **MIDI does not:** of 37 parts of a song,
  17 change on the way out and back, and the export names one of them. The normal studio export names none.
- **New fault:** the copyright line of an imported MIDI file is kept inside the song, but no later export writes it or says so.
- **A stored version still has no model id.** After a proposal is accepted, the version says "user" and names no model.

Every planted fault was reported; A4b and A6 have none of their own. Both items can be closed as "run"; the failures below belong to the ids named.

## RP-398: what was stored

| Id | Case | Stored | What the person sees | Result | Planted fault |
|---|---|---|---|---|---|
| A1 | Same edit sent twice on one base | Once | "base_revision ... is not the head of 'main' ...; nothing was changed", exit 7 | pass | reported: note moved twice, note added twice |
| A2 | Two edits on one base | The first | The same text. It names no note and no bar | pass | reported: first edit gone |
| A3 | Process stopped during an edit of 500 notes, 80 times, then sent again | 38 times nothing, 42 times all; after the second send always once | Second send: exit 0 in the 38, exit 7 in the 42 | pass | reported: 1000 notes |
| A4 | Refused edit in a locked section, then a valid edit | The valid edit | "change alters locked material: section:verse" | pass | reported: valid edit missing |
| A4b | The same as one script of four lines | Not the valid edit: the script ends at the refused line | "line 3 (edit apply) failed". Only the transcript says that 3 of 4 lines ran | as designed | none |
| A5 | Two drafts change the same note | The target keeps its own change; the other stays in its draft | "1 conflict(s) must be resolved in the studio". The note's number is only in `--json`, without a bar | pass | reported: no conflict, "already part of branch" |
| A5 | Two drafts change different notes; then the same merge again | Both, once | Second time: "already part of branch 'main'" | pass | reported: one edit missing |
| A6 | Two processes at once, 20 times | Always one of the two | 14 times "in use", 6 times "stale", exit 7 | pass | none of its own; same measure as A1 |
| A7 | One proposal accepted twice | Once | "is already accepted" | pass | reported: 4 versions, not 3 |
| A8 | An older MIDI file is taken in with `reimport` after an edit | A new version in which the edit is undone | "version #3 ... is kept". It does not say that the edit is undone | **fail** | the check passes once the sentence is added |

A3 stops were spread over the whole edit (329 ms), 60 of the 80 around its end. In A5 the second edit was left out as the planted fault.

**MG-3934 (read, not run: the window cannot be driven here).** `EditAutosave::finishAsync` in `src/workspace/autosave.cpp` clears the whole
waiting list when the store in flight is refused or changes nothing. `StudioDocument::settleStore` in `src/gui/document.cpp` then only
sets an error code and shows the stored song again. MG-4265 (open) covers the same lines. The command line shows the wanted behaviour (A4).

## RP-400: what survives

One song written by hand, with one of everything that the song model holds, cut into 37 parts. "named" means lost or changed, and the
text or report has a word for it. "silent" means that it has none.

| Route | kept | named | silent |
|---|---|---|---|
| Project file | 37 | 0 | 0 |
| Archive | 37 | 0 | 0 |
| MGL (`mgl decompile --notes`) | 17 | 17 | 3 |
| MIDI, `studio export --format mid` | 20 | 0 | 17 |
| MIDI, the same with `--export-report` | 20 | 1 | 16 |
| MIDI, with `--export-report --song-marks` | 21 | 1 | 15 |
| MIDI, `midigenesis_ws export` | 20 | 1 | 16 |
| MIDI taken back into the same song (`reimport`, no locks) | 22 | 1 | 14 |

| Part | MIDI | MGL |
|---|---|---|
| Notes: count, start, pitch, loudness | kept | kept |
| Tempo and metre changes, one tempo inside a bar | kept | kept |
| Key changes, also D phrygian | kept; the report names the approximated signature | lost, named |
| Bends, controllers | kept | kept |
| Programme changes, pressure | kept | lost, named |
| Section names, places and kinds | kept | kept |
| Length of a note that overlaps the same key | shortened, named only with a report or in `midigenesis_ws export` | shortened, named |
| Section energy and tension | **silent** | kept |
| Chords (one chord, only in bar 1) | **silent**; kept with `--song-marks` | lost, named: chords must cover whole sections |
| Locks (track, section, note, chord, region) | **silent** | lost, named |
| Mute and solo (the muted part is written as a normal part) | **silent** | lost, named |
| Articulation signs | **silent** | kept |
| Motifs, comment, engine name | **silent** | lost, named |
| Track group, seed | **silent** | **silent** |
| Release loudness | kept | **silent** |

- The studio export shows two fixed notices (no sound in MIDI, one metre at a time), and so looks complete. The import of that file ends
  with "nothing dropped". That is true for the file, not for the song.
- `reimport` refuses a song with locks and says why. For a song without locks the new version loses chords, motifs, energy, mute, solo,
  group, comment and articulation. The text names only the release loudness of one note. The note in the file was changed on purpose, so 13 of
  the 14 silent parts are losses.
- The "silent" for the note length in the last row was shown at the export before it.
- `midigenesis export` (the bundle) lists four kinds of loss for the score and two for MIDI, but none of the silent ones (ran).

**Planted faults.** One key change, one bend and one note taken out of the MIDI file: all three reported as changed. The key line hidden
from the MGL text: the verdict turns from "named" to "silent". `studio export verify` refuses the changed file (`take_differs`, exit 5) and
accepts the untouched one.

### Files from other programs

| Put in | Result | Named? |
|---|---|---|
| Key change at a bar line, tempo inside a bar, metre change at bar 33, marker, bank, bend | kept at the same tick | not needed |
| Key change in the middle of bar 5 | moved to bar 6 | "key_misaligned x1", without the bar |
| Text, lyric, instrument name, cue point, time code, own data | lost | only as "6 unsupported meta event(s)" |
| System message | lost | yes |
| Note without an end | closed at the end | yes |
| **Copyright line** | kept in the song as `licence`; missing in every later MIDI file | **no**, neither at import nor at export |
| Score with a grace note, lyric and words | left out | yes, each by bar |

Planted: without the lyric in the file the check finds 9 lost events, not 10. Without the grace note its line goes away.
With `--licence` given by hand the copyright is in the file and in the text, so the check can see it.
`midigenesis_ws import` does not take a score (MG-1618, open).

### Ids in a stored version

`history list` and `revision show` together keep: song, version, parents, author, program version, compiler. Not shown there: the **model** and the
**commit of the program** ("midigenesis 0.1.0" is the same for every build). Planted: with the author removed, the check reports it.

After `studio role run` with a mock and `proposals accept`, the version in `main` has author "user", an empty role and no model. The role
stands only inside the reason text. The candidate behind it names the model as "host-assistant-unreported"
(`src/mcp/tools/song_workspace_tools.cpp:140`), although the program itself chose the provider. The ledger's fixture "a version saved
without a model id is refused" therefore fails.

## Failures and where they belong

| No. | Failure | Repeat | Code on main | Id |
|---|---|---|---|---|
| 1 | A refused edit takes later valid edits with it in the window | not run | `src/workspace/autosave.cpp`, `finishAsync` | MG-3934, MG-4265 |
| 2 | The MIDI export does not name chords, energy, motifs | `sh go.sh losses` | `src/export/package.cpp:1296` | MG-4005 |
| 3 | A muted part is written without a word | same | same | MG-4195 |
| 4 | Locks, solo, articulation, comment and group are lost without a word | same | same | none found: add to MG-4005 (P1) |
| 5 | The normal studio export does not even name shortened notes and approximated keys | same | `src/cli/studio/studio_album_export.cpp:230` | MG-2722 is near, but does not say it (P2) |
| 6 | The copyright line is never written again | `sh go.sh foreign` | read at `src/midi/smf.cpp:889`; no export reads it | none found (P3) |
| 7 | `reimport` does not say what it drops or undoes | `sh go.sh losses`, `sh go.sh once` | `src/workspace/midi_reimport.cpp:67` | none found (P4) |
| 8 | Lyrics and texts are lost as a number only | `sh go.sh foreign` | `src/workspace/legacy_import.cpp:159` | none found (P5) |
| 9 | No model in the accepted version | `sh go.sh ids` | above | MG-3998, MG-4146, MG-2273 AC-4; the role run: P6 |

### Proposed lines

- **P1, add to MG-4005:** the export also names locks, solo, articulation signs, the comment and track groups, one line per kind with
  its count. Test: the song of `losses.py`; a part is listed if and only if the import has lost it. Planted: each line removed.
- **P2:** `studio export --format mid` shows the number of changed notes and keys without `--export-report`. Test: an overlap and a phrygian key.
  Planted: today's output.
- **P3 (first, because it is about rights):** a copyright line that came in with a MIDI file or a score is written again on export, or the
  export says that it is left out. A second copyright line is named too. Test: `FIX-COPYRIGHT` in, export, read with another reader. Planted:
  today's output.
- **P4:** before it stores, `reimport` compares the file with earlier versions. If it equals an older one, it names that version and the
  later versions that would be undone, and asks for a flag. It always lists what the new version loses (chords, motifs, energy, mute, articulation).
  Test: A8. Planted: today's text.
- **P5:** the import names the kinds: lyrics, text, instrument names, cue points, each with its count. Test: one of each. Planted: one kind left out.
- **P6, add to MG-3998:** a candidate from `studio role run` stores the provider and model that the program used. Test: `ids.py`. Planted: the
  fixed label.
- **Small:** after a stopped process, a repeated edit is answered "not the head". It could add "the head already holds this edit".

## Not checked

- The studio window: nothing was run there. MG-3934 is read only.
- An interrupted search for candidates, the combined check of a cadence and "expression text kept after import" as an edit setting (RP-398).
- A power cut. Stopping a process does not test the disk.
- MusicXML back into a song folder, and its key and metre changes against the source. No other music program read any file.
- The engineering ledger was searched by words in name, scope, acceptance and notes. "None found" means that and no more.
- The earlier page says that one kind of key change is lost without a notice. The kinds tried here were all kept, moved with a warning, or named.

## Repeat

`rp398-400/go.sh once`, `losses`, `foreign`, `ids`. Work folder and logs: `C:/GIT/MidiGenesis-tmp/research-r/chk-r79`. `once` takes about four
minutes; `once short` leaves out the 80 stopped edits (then A3 has only its planted row).

## The plan (written before any fixture was run, 2026-12-23 05:33 EST)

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

**Changed after the plan:** A7 (one proposal twice) and A8 (`reimport`) were added. The first run of A3 stopped 56 of 60 edits before
anything was stored, so a second run put most stops near the end; the table shows the second. In the first run the planted fault of A3
was only a made-up row; in the second it was stored for real. The first run of `foreign.py` read its own input back; its planted fault
showed that, and it was corrected.

## Second reading by the research lead (2026-12-23, 05:58 EST)

- **P3 repeated with my own file on a newer build (751711186f):** a MIDI file with a copyright line goes in; the stored song keeps the line; both MIDI exports are written without it, and neither their text nor the export report has a word for it. Import says "nothing dropped". Its place in the code (`smf.cpp`, MG-2120) was read.
- The other rows rest on the first reading. RP-400 has its recorded run and is closed. RP-398 stays open for the parts that need the studio window (MG-3934, MG-4265) or a candidate search.
