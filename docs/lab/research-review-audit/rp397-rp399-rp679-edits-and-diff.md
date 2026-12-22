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

## Results (2026-12-22, 17:22 EST)

Both runs finished. All 756 edits, 588 lock cases, 476 comparisons, 109 stale-edit cases, 192 loop cases and the hand
fixtures gave the same result and song hashes twice. Only the order of names in one list and the revision numbers inside
one message differed. Every planted failure was found; the key is a special case, see below.

### RP-397: edits stay in their place, with one exception

- 703 of 756 edits were accepted; 684 changed something, 19 changed nothing. All 3,515 planted changes were found.
- All kinds but `auto revise`: 0 of 695 accepted edits changed anything outside their place.
- `auto revise`: 8 of 8 edits lost the setting `pad_bass_guard` (known, MG-4040).
- Per kind, 23 kinds have 0 of 28 songs with a change outside, interval 0 to 0.123. The songs share engines and kinds share
  songs, so no interval is given for the 695 together.
- Smaller counts: `replace_motif` 15 songs, `mgl fill` 17, `kick-lock` 19 (it moved nothing in any of them, so its scope is
  not tested by the protocol), `auto revise` 8 (on 20 songs no try came closer to the limit).
- 13 changed notes start inside their bars and ring past the end (quantize, move, harmonize); no failure.

**Locks (588 cases, one place each).** No locked note, chord or lock changed.
- 455 were refused because of the lock, with the song unchanged. 56 were accepted with the change elsewhere (`part add`,
  `harmonize`). The other 77 (another refusal, nothing to change, no place) say nothing about locks; all of `beat-feel` and
  `kick-lock` are among them.
- Of the 455, 56 are `auto revise`: it was refused on all 28 songs, also when the lock was on another part in other bars.

**Hand fixtures.** (a) A change of only the release velocity went through a section lock and a region lock on 28 of 28 songs
(interval 0.877 to 1); the loudness control was refused on 28 of 28. This is MG-3955. (b) Renaming a part gave other notes in
56 of 90 engine-made parts (24 of them only in loudness) and in 0 of 40 parts with written notes; no other part changed.
Five songs were the same under every renaming.

### RP-399: the comparison is right about notes, blind to three things

28 songs in each case. *Right* means equal to my own list.

| Case | Counts of `branch diff` | Items named by the merge preview |
|---|---|---|
| Unchanged copy | right, empty | right, empty |
| Moved, length, loudness, bar transposed, ornaments, note removed, part name, instrument, controller, tempo, mix | right | right |
| Same notes, new numbers | wrong: all counted as removed and added | wrong |
| Release velocity | wrong: no note change | right |
| One setting (`pad_bass_guard` removed) | wrong: only "Plan changed" | wrong: nothing named |
| One chord; one section's energy | right | wrong: nothing named |

So 12 of 17 cases pass on all 28 songs, 5 fail on all 28. `events pair`, which matches by content, called the renumbered notes equal.

**A merge can lose a change without saying so.** A whole-song merge of the branch with the changed chord, energy or setting
ended with success on 28 of 28 songs. The change did not arrive and `left_out` was empty. With `--bars 1-LAST` the
chord and the energy are taken; the setting is still neither taken nor named.

### RP-679: the two falsifiers that can run

**A disjoint edit is accepted.** Other part and other bars: 28 of 28 (0.877 to 1). Other part, same bars: 25 of 25 (0.863 to 1);
three songs had no such place. Both edits were there each time and nothing else changed. Controls: without the flag 28 of 28
were refused as stale; with the same notes changed 28 of 28 were refused, song unchanged, with part and bar named.

**A broken earlier limit is refused and named.** Tempo, metre, length, sections and the note count at a place: 24 of 24 each
(0.858 to 1), the draft kept and the limit named, but never a bar.

- *Key: mostly not tested.* My planted change of the `KEY` line broke the measured key on only 2 songs; both were
  refused and named. On 16 songs the measure still said the brief's key was met; on 6 it was not met before.
- *The control was refused on 1 of 24 songs* (main-13), naming the note count. A repair step draws the engine parts with a new
  seed, so the "unchanged" plan gave another song. The refusal was right, my control was not; for the note count on
  main-13 the cause is therefore open, which leaves 23 clean cases.

The other three falsifiers cannot run (reasons in the protocol). RP-679 stays open for them.

### Not planned: does automatic revision start from the song?

Added after reading `revision_arms.cpp:125-127`, which makes a new song from the plan at seed 1. Scripts `x_extra.py`
0b870617f8812274 (run twice, equal) and `x_after.py` f80847a62984a83d (merge preview, run once).

- One note was changed by hand on the main branch, then `studio auto revise` worked on another part. The hand edit was missing
  in its draft on 28 of 28 songs, with no message. The merge preview then lists that note as a change to take: merging the
  draft would undo the hand edit.
- A song made at seed 2 came back as the seed 1 song in 21 of 21 songs where the seed matters.
- A repair that removes the limited part altogether ends the loop with an error, not a refusal, on 24 of 24 songs.
- `kick-lock --window 240` moved bass notes on 12 songs; only starts and lengths of bass notes changed. With the rest written
  `r`, `replace_motif` worked on 10 of 10 songs that had been refused, with nothing outside changed.

### Product findings

| Finding | Where | Basis |
|---|---|---|
| `auto revise` ignores the current song: hand edits and the seed are lost. Wider than MG-4040 | `revision_arms.cpp:125-127`, `studio_auto.cpp:769` | two runs, and code |
| `auto revise` cannot run on a song with any region lock; the message speaks of permission to unlock | same; the fresh song carries no locks | two runs; the cause is from code |
| A whole-song merge drops chord and section changes silently | `src/workspace/merge_action.cpp:150` sets them only with bars; `selective_merge.cpp`, step 3 | two runs, and code |
| Settings are neither compared, merged nor named as left out | `version_diff.cpp`, `selective_merge.cpp` | two runs, and code |
| `mgl fill` is refused at every place tried (28) on the 4 plans whose drums have a `PARAM` its fill engine lacks | `src/mgl/fill.cpp:66-82` swaps the engine and keeps the parameters | two runs, and code |
| Renaming still changes notes: the stable mode of MG-1271 is reached only by its test | `include/midigenesis/mgl/compiler.h:58` | two runs; the cause is from code |
| `replace_motif` accepts a rest only as `r`; plans write `R`, and the message calls it a pitch out of range | `semantic.cpp:365` | 10 songs, twice |

The exact command of every case is in `commands.jsonl`. **Not checked:** the window, MCP tools, chart edits, `plan apply`, re-import; the plan text after a patch or fill; the quote and
the seam of P2; locks for `beat-feel` and `kick-lock`; sound.

### Sentences in the paper

The papers describe an older pinned build. Nothing there is contradicted; two sentences could add a later test.
- `docs/lab/paper/manuscript.md:377` (and :434 in like words): "three-way merge whose behaviour under interleaved editing is untested."
  Proposed: "... is untested on this build. On a later build, 53 of 53 constructed edits in another part were kept beside
  an accepted proposal and 28 of 28 edits of the same notes were refused (exploratory, RP-679)."
