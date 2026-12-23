# Is an edit wrongly refused when the lock is on another part? (RP-790)

Plan written 2026-12-23, 08:38 EST, before any program was started. Everything here is exploratory. Nothing was listened to.
Results are added below the plan; the plan is not changed after a result.

## Plan

### Question

A lock should protect what is locked and nothing else. For every kind of edit that the command line offers:

1. Is an edit that leaves the locked place alone accepted?
2. Is an edit of the locked place refused, or is the locked place at least left as it was?

RP-397 asked only the second question, with one kind of lock, for 20 kinds of edit. It asked the first one for `auto revise` only,
and that failed on 28 of 28 songs (repaired by MG-4158).

### How a case is judged

Each edit is first made on the song **without a lock** (the control). My own script compares the control with the song and lists what
changed. It then asks whether anything in that list is protected by the lock. The answer does not come from the program.

| The control changes the locked place | The program refuses | The program accepts, locked place as before | The program accepts, locked place changed |
|---|---|---|---|
| no | **wrong refusal** | right | **silent change** |
| yes | right refusal | right (left alone) | **silent change** |

A control that is refused, or that changes nothing, tests nothing. It is counted apart. An accepted edit that changes nothing under the
lock although the control did, and did not touch the lock, is counted as **silently dropped**.

What a lock protects, from the contract in `region_locks.h` and `lock_check.h` on main `c5a5429958`:

- *track*: everything about the part;
- *bars* (a region lock on one part): its notes that sound there, its controllers there, the chords there, and the tempo, metre, key and
  controller values in force there;
- *section*: the same for all parts, and the section's own entry;
- *chord*: that one chord.

Notes are compared by start, length, pitch, loudness, articulation, theme mark and release. New note numbers for equal notes are
counted apart, because a region lock also protects the numbers.

### Places

- *Edit place*: a pitched part made by an engine, in the first four bars of one section, with at least 4 notes there. Drawn with seed 102.
- *Lock on another part*: another pitched part, another section, not a neighbour where the song allows it. In half of the songs before
  the edit place, in the other half after it.
- *Lock on the same part in other bars*: bars lock only.
- *Planted fault*: the lock on the edit place itself, all four kinds.

### Kinds of edit

The 20 kinds of RP-397 that change notes (6 of `edit apply`, `part add`, `part alternatives` with and without `--context`, `merge --bars`,
`merge --track`, three of `mgl patch`, `mgl fill`, `restyle`, `beat-feel`, `shape`, `harmonize`, `kick-lock`), and these, never tried
with a lock on another part:

- settings and locks: `edit tuning`, `edit hook`, `lock add` (another lock), `lock remove` (another lock);
- `mgl patch`: `revise_chord`, another instrument by `adjust_track`;
- whole songs: `plan apply` (one part changed; tempo changed; a section added at the end), `mgl compile --base`, `reimport` of a changed
  MIDI file, `revision restore`;
- branches: `branch merge` of a whole song, `branch promote`, `proposals accept` of a proposal made before the lock;
- `command change.commit`: a controller, a chord split in two, the tempo in a few bars, a part renamed, a part removed, a new part with
  the name of the locked part, the energy of one section;
- `shape --tempo-map`, `beat-feel` with swing in the whole part, `auto revise`.

Not tried: the window, the MCP tools, chart files (they hold no locks), `pipeline` (writes MIDI only), commands that make a new song
(`generate`, `compose`, `song-from-source`, `song create`), `auto run` and `auto album` (they work from a plan on a draft).

### Songs, build and order

- The 28 songs of RP-397 (24 plans of `tests/fixtures/r6/main`, 4 of the album fixture), copied by the earlier run. They are taken in an
  order drawn with seed 102. No new song is started after 09:28 EST and no program after 09:35 (times moved
  by the research lead before the first run; the first version of this plan said 09:45 to 10:20). The number of songs is reported.
  (09:14 EST, with 8 songs done: the lead lifted the stop at 09:35. The remaining songs of the same order follow; no new song after 10:15.)
- Build: `MidiGenesis-tmp/check-751711186f/bin` (main `c5a5429958` merged with work that is not yet gated). Findings are read again in
  the code of `c5a5429958`.
- Script: `MidiGenesis-tmp/research-r/runs-102/locks.py`, sha256 `24d197fc4f9882c1…` before the first run. Its own functions were tried on
  28 songs exported by an earlier run, without starting a program. If a command line turns out wrong, the script is repaired and the change is named.
- The first song is run twice in separate folders; the two must agree.

### Faults expected from reading the code (read, not run)

1. `kick-lock` has no lock check at all (`src/cli/main.cpp`, `rhythm_guide.cpp`): silent change expected.
2. `shape --tempo-map` checks the notes only, not the tempo in bars under a region lock: silent change expected.
3. `reimport` refuses every song that has any lock (`midi_reimport.cpp:77`): wrong refusal expected.
4. `plan apply` and `compile --base` refuse any other tempo as soon as one lock exists, also a tempo outside the locked bars
   (`compiler.cpp:633`): wrong refusal expected.
5. A chord lock is kept by the chord's place in the list (`service.cpp:605`): splitting an earlier chord may count as a lock change.
6. The lock name of a part changes when a second part gets the same name (`state.cpp`, `trackLockKey`): the same effect.
7. A merge that brings a controller of a part asks about a lock on that part in other bars (`selective_merge.cpp`, `controlsLocked`).
8. `plan apply` does not see a region lock when it is the only lock (`editor.cpp`, `compositionHasLocks`): all notes get new numbers, so a
   change in another part counts as a change of the locked bars: wrong refusal expected.

Three of these are already ordered: 1 is MG-3936, 2 is MG-3937, 8 is MG-3933 (all pending in the engineering ledger of 2026-12-23).

### What would make the result void

- A planted fault that is accepted with the locked place changed is a finding. A planted fault that my script calls "not touched" is an
  error of my script, and the kind is void until it is explained.
- Check of the script: in every accepted case one note, one controller or one setting under the lock is changed afterwards in a copy; the
  script must report it.

## Results (2026-12-23, 08:50 to 09:57 EST)

Exploratory. The build is not gated and the songs are made up. "Ran" means seen in a run; "read" means seen in the code of main `c5a5429958`.

### Answer

- **Yes, some edits are wrongly refused.** 282 edits that did not reach the locked place were refused, and 2,897 were accepted.
  This is no failure rate: 240 of the 282 come from six variants of one command, `plan apply`.
- The 282 have five causes (table below). They hold in every song where the case exists. In none of the 282 does the text
  name the lock that stopped the edit.
- **Three commands change a locked place without a word.** `kick-lock` and `shape --tempo-map` are faults, both already ordered.
  Another instrument for a part with locked bars is a written limit, not a fault.
- 39 of the 52 tested kinds of edit had no wrong refusal and no silent change.
- `auto revise`, the fault of RP-397, is repaired (ran): 36 of 36 edits with a lock on another part were accepted, on 9 songs, with the
  same result as without a lock. MG-4158 holds.

### Wrong refusals

| Cause | Where a lock on something else stops the edit | Cases | Known |
|---|---|---|---|
| 1. A lock on some bars makes the song leave its plan | every `plan apply`, also of a change in another part | 138 | partly: MG-3933 |
| 2. A plan with another tempo is refused as soon as a part, a chord or a section is locked | `plan apply` | 102 | no |
| 3. A chord lock is remembered by the chord's place in the list | splitting an earlier chord, by hand or by a merge | 18 | no |
| 4. A merge asks about a controller if the part has locked bars anywhere | `branch merge` | 15 | no |
| 5. `shape --tempo-map` refuses every song with a locked section | `shape` | 9 | partly: MG-3937 |

1. Ran: after `studio lock add --kind region`, and nothing else, `studio plan show` says `detached` (3 of 3 songs). After a track, section
   or chord lock it says `attached`. `plan apply` then says "Compiling replaces the notes you edited by hand", although no note was edited.
   With `--replace` it says "lock changes need kind lock_change". So a song with locked bars can't take any plan. Read: `withoutLocks`
   (`src/workspace/plan_bridge.cpp:19`) removes all lock marks but not `locks.regions`, so `sameMusic` sees other music. The second message
   comes from `compositionHasLocks` (`src/mgl/editor.cpp:405`), which does not look at region locks.
2. Ran: a locked bass and a plan that is faster in four bars where only tempo changes: "the plan's PPQ, tempo or meter map differs from
   the base composition's time map". No lock is named. Without a lock the same plan is applied. Read: `compiler.cpp:633`. A locked part or chord does not
   protect the tempo (MG-3558, "Limits"). The roles already have a way out (`state.cpp`, plan revision: compile afresh, then check the locks).
3. Ran: the chord in bar 37 is locked, a chord in bar 13 is split in two: "lock changes need kind lock_change". 9 of 9 songs with the
   locked chord after the split, 0 of 6 with it before. Read: `lockSummaryOf` (`state.cpp:240`) stores the number of the chord;
   `service.cpp:605` compares the numbers. The check of the content itself (`lockViolations`) finds the chord wherever it is.
4. Ran: a branch adds a controller in bars 13–16; bars 37–40 of the same part are locked. The merge says "1 conflict(s) must be resolved"; the
   only allowed answer is to leave the change out. 15 of 15 songs. The same change made directly is accepted. Read: `controlsLocked` in
   `selective_merge.cpp:712` asks whether any region lock covers the part, not whether the change lies in its bars.
5. Ran: the tempo change lies in the last bar of the song, the locked section is elsewhere. Read: `main.cpp:1843`.

### Silent changes

| Edit | Locked place changed | Known |
|---|---|---|
| `kick-lock`, with the bass locked as a part, in bars or in a section | 23 of 23 cases that reach it, on 7 songs | MG-3936, pending |
| `shape --tempo-map`, tempo inside locked bars | 9 of 9 | MG-3937, pending |
| another instrument for a part with locked bars or in a locked section (`mgl patch`, `change.commit`, `branch merge`) | 118 of 118, and 1 merge | written limit of MG-3558 and MG-3561 |

The last row is what the specifications say under "Limits": a lock on bars does not hold the part's instrument. My plan had counted it as
protected. MG-3561 is not clear here: FR-001a wants an instrument that changes locked bars to be a conflict in a merge, and the assumptions
exclude it. A person who locks bars hears them with another instrument and gets no word. Whether that should be said is a product decision.

### Planted faults: the lock on the edited place

- 1,451 edits that would change the locked place were refused, 158 left the place as it was, 73 changed it. The 73 are the rows above
  (60 instrument, 12 `kick-lock`, 1 `shape --tempo-map`).
- `mgl fill` edits the drums, which my places never lock. Three extra cases on one song (drums locked, the fill bar locked, the section
  before locked) were refused; a lock on another bar of the drums was accepted.
- `auto revise` with the edit place locked: refused for a part and a section lock; with locked bars no try is kept. 27 of 27 cases left the place as it was.
- 118 edits were refused although the locked thing itself would not change (78 `plan apply` with another tempo, 25 `shape --tempo-map`,
  15 `plan apply` with a new last section). They have causes 1, 2 and 5, or the command was aimed at the locked part itself (15).

### Do the messages name the lock?

Of the 2,130 refusals, 1,146 name the lock, 369 say that something is locked but not what, and 615 do not speak of a lock.
The 615 are merges (210) and `plan apply` (405). A merge says only "9 conflict(s) must be resolved in the studio"; the reason "locked" is in the `--json` report.
After "keep current" for the only conflict, the merge says that the branch "has no change for this target", which is not true (ran, one case).

### What was expected and did not happen

- Expected 3 (`reimport`): it does refuse every locked song (135 of 135). But reading a MIDI file back changes chords, themes and
  settings in the whole song, so the locked place is always reached. A right refusal, and the text gives a way out.
- Expected 6 (a second part with the locked part's name): accepted in 15 of 15 songs, the lock stays on the right part.

### Counts per kind of edit

15 songs. "Not reached": the edit without a lock leaves the locked place alone. "Elsewhere" has five locks per song (part, bars, section
and chord of another part; other bars of the same part), "edit place" has four.

| Edit | Songs | Elsewhere, not reached: accepted / refused | Elsewhere, reached: refused or left alone / changed | Edit place, reached: refused or left alone / changed |
|---|---|---|---|---|
| `edit apply: modify` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `edit apply: move` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `edit apply: remove` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `edit apply: add` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `edit apply: transpose` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `edit apply: quantize` | 10 | 50 / 0 | 0 / 0 | 30 / 0 |
| `part add` | 15 | 75 / 0 | 0 / 0 | 15 / 0 |
| `part alternatives` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `part alternatives --context` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `merge --bars` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `merge --track` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `mgl patch: regenerate_phrase` | 6 | 30 / 0 | 0 / 0 | 18 / 0 |
| `mgl patch: adjust_track` | 15 | 46 / 0 | 29 / 0 | 45 / 0 |
| `mgl patch: replace_motif` | 12 | 49 / 0 | 11 / 0 | 6 / 0 |
| `mgl fill` | 9 | 45 / 0 | 0 / 0 | 0 / 0 |
| `restyle` | 9 | 45 / 0 | 0 / 0 | 27 / 0 |
| `beat-feel --regions` | 10 | 50 / 0 | 0 / 0 | 30 / 0 |
| `shape` | 15 | 46 / 0 | 29 / 0 | 45 / 0 |
| `harmonize` | 15 | 18 / 0 | 57 / 0 | 45 / 0 |
| `kick-lock` | 7 | 24 / 0 | 0 / **11** | 0 / **12** |
| `edit tuning` | 15 | 75 / 0 | 0 / 0 | 0 / 0 |
| `edit hook` | 15 | 75 / 0 | 0 / 0 | 0 / 0 |
| `lock add: a third part` | 15 | 75 / 0 | 0 / 0 | 0 / 0 |
| `lock remove: a third part` | 15 | 75 / 0 | 0 / 0 | 0 / 0 |
| `mgl patch: revise_chord` | 15 | 36 / 0 | 39 / 0 | 22 / 0 |
| `mgl patch: adjust_track, instrument` | 15 | 46 / 0 | 0 / **29** | 15 / **30** |
| `plan apply: one part silent in one section` | 15 | 45 / **30** | 0 / 0 | 45 / 0 |
| `plan apply: tempo` | 15 | 0 / **30** | 45 / 0 | 30 / 0 |
| `plan apply: tempo in the bars` | 12 | 0 / **60** | 0 / 0 | 24 / 0 |
| `plan apply: a section at the end` | 15 | 35 / **30** | 10 / 0 | 13 / 0 |
| `plan apply --replace: one part silent` | 15 | 45 / **30** | 0 / 0 | 45 / 0 |
| `plan apply --replace: tempo in the bars` | 12 | 0 / **60** | 0 / 0 | 24 / 0 |
| `mgl compile --base: one part silent` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `reimport` | 15 | 0 / 0 | 75 / 0 | 60 / 0 |
| `revision restore` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `branch merge: whole song` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `branch merge: a controller` | 15 | 60 / **15** | 0 / 0 | 45 / 0 |
| `branch merge: a chord split` | 15 | 66 / **9** | 0 / 0 | 45 / 0 |
| `branch promote` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `proposals accept` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `proposals accept: made before the lock` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `change.commit: a controller` | 15 | 75 / 0 | 0 / 0 | 45 / 0 |
| `change.commit: a chord split` | 15 | 66 / **9** | 0 / 0 | 45 / 0 |
| `change.commit: tempo in the bars` | 15 | 75 / 0 | 0 / 0 | 30 / 0 |
| `change.commit: part renamed` | 15 | 75 / 0 | 0 / 0 | 15 / 0 |
| `change.commit: part removed` | 15 | 46 / 0 | 29 / 0 | 45 / 0 |
| `change.commit: a second part of that name` | 15 | 75 / 0 | 0 / 0 | 15 / 0 |
| `change.commit: energy of a section` | 15 | 75 / 0 | 0 / 0 | 15 / 0 |
| `shape --pedal --expression` | 15 | 45 / 0 | 30 / 0 | 45 / 0 |
| `shape --tempo-map` | 15 | 52 / **9** | 6 / **8** | 5 / **1** |
| `beat-feel --swing` | 10 | 31 / 0 | 19 / 0 | 30 / 0 |
| `change.commit: instrument` | 15 | 46 / 0 | 0 / **29** | 15 / **30** |

`mgl compile --base` with another tempo is refused with and without a lock, so it tests nothing here.

### Changes to the script, and limits

- After the first trial on `main-24` the script was repaired: it answered a question about the plan that a merge asks only sometimes
  (a wrong refusal made by my script), drafts now start from a song with one hand edit, and `plan apply --replace` was added. An instrument change
  through `change.commit` was added before the main run. `auto revise` found no better try at my places, so it got its own script with up to
  four places per song (all 28 songs, 9 with a hit).
- `main-24` was run twice: 485 of 485 equal cases agree. In all 4,413 accepted cases the script found the change planted under the lock.
- 15 of the 28 songs. The computer was busy after 09:20 and I stopped to leave time for the special cases. 17,492 commands in the main
  runs, no crash and no timeout.
- One seed, one edit place per song, locks one at a time. Not tried: locks on single notes, two locks together, window, MCP tools.
- Scripts, commands and result tables: `C:/GIT/MidiGenesis-tmp/research-r/runs102/` (`locks-2.py`, sha256 `6b86b04eb275d47a…`; `revise.py`, `plan_state.py`,
  `last.py`; results in `a/`, `b/` and the text files). The song folders were deleted; the plans are
  in `runs-8/in/`. During the runs the folder was called `runs-102`, and `locks.py` of the plan is now `locks-first.py`.

### Ready engineering items

No numbers are taken here; engineering gives them.

**A. A lock on some bars does not detach the song from its plan** (small; addition to MG-3933 or its own number)
- Change: `withoutLocks` in `src/workspace/plan_bridge.cpp` also removes `locks.regions`. `compositionHasLocks` sees region locks (this
  half is MG-3933).
- AC-1: import a plan, add a region lock: `plan show` still says `attached` [plant: the present `withoutLocks`].
- AC-2: then `plan apply` of a plan that changes another part is accepted without `--replace`, and the locked bars and the lock are as before.
- AC-3: `plan apply` of a plan that changes the locked bars is refused and the text names the region lock.
- AC-4: one note changed by hand still detaches the plan.

**B. A plan with another tempo is refused only when it changes locked bars** (medium)
- Change: `loadPlan` (`src/orchestration/workbench.cpp`) no longer stops at `mgl.compile.timeline_mismatch`; the lock check decides.
- AC-1: part or chord locked, another tempo in the plan: applied, the locked part or chord is as before [plant: today's comparison].
- AC-2: section or bars locked, tempo changed only outside them: applied. AC-3: tempo changed in them: refused, the text names the lock
  and the tempo.
- AC-4: a locked part that was edited by hand after the plan keeps its hand edit, or the plan is refused with the lock named.

**C. A chord lock follows its chord** (small)
- Change: the commit check compares locked chords by start and content, as `lockViolations` does, not by number. Stored lock lists keep their form.
- AC-1: the last chord locked, an earlier one split: accepted, by `change.commit` and by `branch merge`, and the same chord is locked afterwards [plant: the comparison of numbers].
- AC-2: clearing the chord lock in the same change is still refused.

**D. A merge asks about controllers only when they are in, or sound in, the locked bars** (small)
- Change: `controlsLocked` in `selective_merge.cpp` compares the controllers inside the lock's bars; `trackHeardOtherwise` already covers the values that enter them.
- AC-1: controller in bars 13–16, lock on bars 37–40 of the part: merged [plant: the present test]. AC-2: controller in bar 38: conflict
  "locked". AC-3: a value set in bar 13 that still holds in bar 37: conflict.

**E. Texts** (small): a merge that stops says how many of the conflicts are locked and by which lock; "has no change for this target"
is not said when the person kept the current side.

**For MG-3937:** also accept `shape --tempo-map` when the locked section lies outside the bars whose tempo changes (19 of 19 such cases
are refused today). **For MG-3936:** 23 of 23 cases on 7 songs confirm it.

### Ready text for the research ledger (RP-790)

> 2026-12-23: Ran, exploratory, ungated build, 15 made-up songs, 52 kinds of edit, and `auto revise` on 9 songs. With the lock elsewhere, 2,897 edits
> were accepted and 282 wrongly refused, from five causes: plan apply beside locked bars, plan apply with another tempo, a chord split
> before a locked chord, a merged controller, `shape --tempo-map` beside a locked section. `auto revise` is repaired (36 of 36). Planted
> faults: refused or left alone, except `kick-lock` (MG-3936), `shape --tempo-map` (MG-3937) and the instrument (written limit).

### Ready paper pair

**1. Section 9.2, limitation 6, `technical-report.md`**

OLD:
```
Other edit kinds with a lock on another part were not tested.
```
NEW:
```
A later exploratory check (RP-790, another ungated build, 15 made-up songs, 52 edit kinds) found that most kinds pass, but not all: 282 edits that did not reach the locked material were refused and 2,897 were accepted. The refusals have five causes, most of them in applying a whole plan to a song with locks (`research-review-audit/locks-on-other-parts.md`). This is not a rate: the edits were chosen, not sampled from use.
```

### Second reading (research lead, 2026-12-23)

- **Ran again with my own script on `main-03`** (same build, fresh song folders). Bars of the bass locked: the plan is `detached` at once, and a plan
  that only silences the keys in the outro is refused with "replaces the notes you edited by hand". The bass locked as a part: that plan is
  accepted, but the same plan with another tempo is refused with `mgl.compile.timeline_mismatch`. Without a lock both are accepted. No
  message names the lock. So causes 1 and 2 hold.
- **Read again on main c5a5429958:** causes 1, 2, 4 and 5 stand in the code as described. For cause 5 the program's own message does say
  "locked section", and the refusal is deliberate, because a value set before the locked bars still sounds in them. So item 5 is too
  strict for a tempo change after the locked section, not a slip.
- The 282 add up from the table: 240 `plan apply`, 15 and 9 merges, 9 chord splits, 9 `shape`.
- My try of `kick-lock` moved no note in `main-03`, so it tests nothing; the 23 cases above are not repeated.
- `state.cpp` in this page is `src/orchestration/state.cpp`.
