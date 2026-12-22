# Do edits stay in their region, and does the diff tell the truth? (RP-397, RP-399, RP-679)

Protocol written 2026-12-22, 15:25 EST, before any command ran on one of the songs below. Only a made-up song was used
until then. Everything here is exploratory. Nothing was listened to and no song is called better than another. Results
are added below the protocol; the protocol is not changed after a result.

## Protocol

### Questions

- **RP-397.** A command says it edits one place. Is every note, controller, name, chord and setting outside it unchanged?
- **RP-399.** Does the comparison of two versions report exactly what was changed, by my own list?
- **RP-679.** Of the five falsifiers for locks and scoped edits, two can run now. Do they hold?

### Inputs

- 24 committed plans (`tests/fixtures/r6/main/*.mgl`) with their brief targets, and the 4 songs of the album fixture
  (`tests/fixtures/album`): 28 songs. Seed 1. The list of 52 file hashes has sha256 `a92437d0…c5278762`.
- Programs: the read-only drop `build-proto-a9fe87a1e0`, copied and checked against its sums.
  `midigenesis.exe` 6bb82e9b…564517d8, `midigenesis_ws.exe` 1de19ec2…e55c043.
- Scripts, in the work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-8/` (sha256, first 16 digits): `common.py`
  39e98f7b817cc4e1, `lib8.py` 0524b487c70cde14, `a_edits.py` ae9fa8dcfe276433, `b_diff.py` b14d8417842ed586,
  `c_falsify.py` 3851604da6902e18.
- Every command line is kept in `commands.jsonl` there. No model, no network, no audio.

### RP-397: 27 kinds of edit on each of 28 songs

A place is one pitched part in the first four bars of one section, with at least 4 notes. The order of places is drawn
once per song and kind. The first place that the command accepts is used, at most 8 are tried; the refusals are kept.

| Kinds | What may change |
|---|---|
| `edit apply`: modify, move, remove, transpose, quantize | the named notes |
| `edit apply`: add | one new note |
| `edit tuning`, `edit hook`, `lock add` (region, part, section) | the one setting or lock mark |
| `part add`, `part alternatives` (with and without `--context`) | the new part; the part's notes in the bars, and its engine record |
| `merge --bars`, `merge --track` (the other branch was changed in two or three places) | the chosen bars or part only |
| `mgl patch`: regenerate_phrase, adjust_track, replace_motif, revise_chord | notes in the bars; loudness of the part; notes where the theme is played, and the motif list; chords with the old name |
| `mgl fill` | the drums in the bar before the section |
| `auto revise`, located repair, 8 tries | the part's notes in the bars |
| `restyle`, `beat-feel --regions`, `shape`, `harmonize`, `kick-lock` | the part's notes in the bars; onsets in the bars; loudness, timing and controllers of the part; new parts, and chords in the melody's bars; onsets of the bass |

A place is judged by the start of a note. New notes that ring past the end of the bars are counted apart.

*Pass, per edit:* nothing outside changed. *Counted apart:* refused everywhere, or accepted with no change at all.

**Locks.** The 20 kinds that change notes, plus `auto revise` with a lock in another part, are repeated on one place whose
bars carry a region lock. *Pass:* refused with the song unchanged, or accepted with the locked notes, the chords there and
the lock itself unchanged.

**Two hand fixtures of the older protocol.** (a) Only the release velocity of one note under a lock is changed, with a
loudness change as control. (b) Each part of the plan is renamed, one at a time, and compiled at the same seed. *Pass:* (a)
refused, (b) same notes. Both are expected to fail (rp-loop-d.md, P1).

### RP-399: 17 cases on each of 28 songs

Unchanged copy; one note moved; one length; three notes louder or softer; one bar transposed; two ornaments added; one note
removed; the same notes under new numbers; part name; instrument; one controller event; release velocity; one chord; one
section's energy; tempo; one setting; a mix of six changes. Two readers: the counts of `studio branch diff`, and the list
of items that the merge preview names. *Pass:* both agree with my list. The diff command gives counts and a sentence, not
the notes. Four cases are also merged for real (chord, energy, setting, release velocity): does the change arrive, and if
not, is it named as left out?

Known before the run, from the made-up song and from the code: new numbers count as removed and added; a setting and a
release velocity give no difference (release velocity: MG-3955). So the open question there is only whether it holds on
every song.

### RP-679: which falsifiers can run

| Falsifier | Now |
|---|---|
| A disjoint edit made meanwhile is accepted | Runs. A stored proposal for one part; then a hand edit elsewhere; then `proposals accept --merge-stale`. Both edits must be there and nothing else changed. Controls: without the flag, and with the same notes changed, it must be refused |
| A broken earlier limit is refused and named | Runs on the 24 plans. The automatic loop gets a scripted answer, inside the program, that breaks one satisfied limit: tempo, metre, key, length, sections, or a note count at a place. The step must be refused with that limit named and the draft kept. Control: an unchanged plan must be kept |
| A minor-ninth clash is named by bar | Cannot run: the clash list is computed but no command shows it; for merges it is owed (MG-2182 AC-3) |
| An edit at the wrong bar is refused | Cannot run: owed (MG-2183 AC-1). No command takes the bar that was meant |
| Both joins of a new passage are measured | Cannot run: no measure of the joins was found |

A limit that is not met before the change cannot be broken; those cases are left out of the count and reported.

### Planted failures

- RP-397: in every edit, five false changes are put into the song afterwards, outside the place: a note's loudness, a note
  removed, a note moved by one tick, a controller added, a setting removed. The check must report each one, and only it.
- Locks: one locked note is changed afterwards and must be found.
- RP-399: a wrong count and a wrong note number are put into my list; the comparison must then disagree.

An edit whose planted failure is missed is void.

### Runs, count and what the answer can be

Everything runs twice in separate folders. The songs after each edit must have the same hashes; a difference voids the case
until it is explained. Counts are given with n and an exact 95% interval (Clopper-Pearson). The 28 songs are not a random
sample, so an interval describes this set only. "Not estimable" and "nothing found" are possible answers.

### Changes from the older protocols (rp-loop-d.md, P1 and P2)

- No test suite is run (rule of this task); the edits go through the command line instead.
- P2's planted quote for the screen and the wrong album seam are not run. They stay open.
- P2 had 6 pairs; here 17 cases on 28 songs, with the merge preview as second reader.
- Not covered: the window, MCP tools, chart edits, `plan apply`, re-import.
