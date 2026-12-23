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
