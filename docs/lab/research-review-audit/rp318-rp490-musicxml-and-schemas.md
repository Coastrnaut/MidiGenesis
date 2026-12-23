# What does a MusicXML score lose, are the export reports true, and three checks of records (RP-318, RP-490)

Protocol written 2026-12-22, 20:14 EST, before any song below was exported here. Only a made-up song (`made.mgl`) and one
four-note exercise (`ex05_triplets`, which is also in the set) had been used to try the scripts. Everything is exploratory. Nothing was listened to.
Results are added below the protocol; the protocol is not changed after a result.

## Protocol

### Questions
- **RP-318, score.** Does the MusicXML score, read by my own reader, say what the song says? Which differences does the program name?
- **RP-318, report.** E07 counted 905 report items in 50 songs and matched none of them to a difference. What are they, and are they true?
- **RP-490.** (a) Does a copied song carry its consent, and does a second song with the same id? (b) Do the commands that exist
  already answer "how did this edit change my song"? (c) Is a changed row of the results registry noticed, and a run whose song file is gone?

### Inputs
- The 50 songs of E07: 26 plans of `tests/fixtures/mgl/corpus` and `genres`, 24 of `tests/fixtures/r6/main/songs`, seed 20261203 as in E07 (list
  of file hashes sha256 `f6d1a4b8…12f1fec1`); the 4 album plans, seed 1 (`803d3578…4ee5642`).
- 28 made-up songs: the 20 of `rp318-rp270-export-and-seam.md` and 8 new ones for scores (`made36.py`): triplets and quintuplets, dotted and odd
  lengths, long notes over bars and metres, chords with several lengths, a held note under a tune, marks, church modes, special characters.
- Programs: read-only drop `build-proto-c1605ffea8`, copied and checked against its sums: `midigenesis.exe` 8221fef4…c97245af, `midigenesis_ws.exe` 97a6425c…331b9d6f.
- Scripts in `C:/GIT/MidiGenesis-tmp/research-r/runs-36/` (first 16 digits of sha256): `common.py` d7793c8c7961cd88, `xml36.py` (reader) 1ce05c2620a8a51e,
  `mid24.py` 9773a825fe585d65, `a_judge.py` 42f8965a1b7075d7, `made24.py` 7c7ce5497ebe05a3, `made36.py` 28d6955f65e1dce7, `a_run.py` adc12ade0b93ba68,
  `b_judge.py` cff0b4be443001a9, `c_damage.py` e4b0a7148e146f59.

### RP-318: commands and comparison
Per song: `mgl compile PLAN --seed S --project F.mgproj` (plans only); `export F.mgproj --dir D --no-audio`; `score-check F.mgproj --json`;
`midigenesis_ws import`, then `studio export --format musicxml` (must give the same bytes).

**The reader** follows the public MusicXML 4.0 standard: positions from durations, chord, backup and forward; ties joined; `attack` and `release`
move the sounding start and end; time modification for tuplets; drum notes through their instrument number.

**Compared with the saved song:** title, part names, sounds, channels, notes (key, start, end, force), marks on notes, tempo, metre, key signature and
scale, controllers, muted parts, sections, chords. Also inside the score: bars as long as their metre, ties that end, and whether the drawn note value is as long as the note.

*Two methods for notes.* A pairs the notes of each key in order. B pairs nothing and counts starts and ends by tick and key. They must agree.

*Named.* A difference is named if an item of `export_report.json` gives its place and value. Else it is silent in the report. Two weaker forms
are counted apart: the report's own number of changed lengths, and the lines of `score-check`, which must equal my list one by one.

*Items.* Each item of the report is tested against both the song and the file: true, false, true in the file only (variations: the changed song is not kept), or open.

*The 905.* The old files are gone, but their hashes remain. If a song's MIDI file has the old hash, the notes are the same, and I work the old items out
again from the rules in the source of that build (3190b5597). The recount must equal the recorded number of items, song by song.

*Pass, per song:* no silent difference. The answer can also be a list of losses.

**Planted failures:** up to 16 kinds of damage in each score, one at a time (note lost, doubled, other octave, start moved by one tick, longer, tie out, key, metre, tempo,
part name, sound, title, channel, mark, dynamics, part lost). A missed kind makes that comparison void.

### RP-490: fixtures
The consent file is my own (`MIDIGENESIS_CONSENT_STORE`); the user's file is never touched. Only the built-in stand-in provider (`mock`) is named; nothing is sent.
- **(a)** Song A is made with a fixed clock and seed and gets consent. Then: a folder copy of A; a backup restored; A exported and imported again; song C made
  a second time with the same clock and seed; all looked at with `consent show`, with the same consent file and with an empty one. Expected from
  `docs/cli/README.md`: "a copied or archived song carries no consent", and a second song with the same id has none.
- **(b)** Seven known edits (add, remove, key, start, length, force, transpose of three notes) as one version. Read `studio branch diff`, `studio song lineage --notes`
  and `midigenesis events pair` on the two MIDI files. For each edit: is the note named with its old and new value? Plant: a version without a change must give nothing.
- **(c)** A copy of the committed results registry, one change at a time in one row (outcome, estimate, reason, claims, result hash, row removed, row twice, row added);
  `mg_evidence results check --root COPY`. Then a made-up run folder with two calls and one song file: `bundle write`, song file removed or emptied, `bundle verify` and `selfcheck`.

### Runs and count
Everything runs twice in separate folders; results and file hashes must be equal. Counts with n; exact 95% intervals (Clopper-Pearson) only for shares of songs,
and they describe this set, which is no random sample.

### Changes from older protocols
E07 rendered audio and used `studio export --format package`; here `export --no-audio` on the same songs. The MIDI part of the report was compared in
`rp318-rp270-export-and-seam.md` on an older build; here its items are only tested for truth.
Known before the run from reading the code: starts and lengths are rounded to 1/32 notes, a note is cut at the next start of its part, no tuplets are
written, and the key signature uses the plain major key for church modes.

## Results
**Interim, 2026-12-22, 20:24 EST: first run only. The second run is made but not compared yet. RP-490 has not run.**

- 82 songs gave a score. In the 50 songs of E07 (68,580 notes) no note is missing or added and no start moved. 25,357 lengths went to the nearest
  1/32 (no report item names them; the report's own count and `score-check` do) and 556 were cut at the next start (all named).
- **The 905 items:** my recount from the old rules equals the recorded number in 50 of 50 songs. The MIDI file has the old hash in 46 of 50; the
  other 4 (cinematic_northern_gate, folk_hill_country, lofi_rain_study, pop_bright_window) are not explained yet.
  Kinds: 259 cut at the next start, 234 same-key overlap in MIDI, 208 chord length, 153 velocities, 33 drum part, 15 key, 3 fine timing.
- Church modes get the plain major key signature in the score: 5 of 50 songs, silent.
- Made-up songs with notes after the last section: 16 notes in 3 songs are not in the score. No report item says so; `score-check` does.
- Planted failures: the first damage script missed some changed key signatures and one octave change. It compared counts only, and several of these
  songs already had a wrong signature. A sharper script (not planned) compares every value; its full table is still to be read.
