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

## Results (2026-12-22, 21:16 EST)

Both runs are equal: 82 songs and the three record checks, same results and same hashes of songs, MIDI files, scores and reports. Methods A and B
agreed in 82 of 82 songs. No song passes the strict rule, because no way names the missing section names.

### RP-318: the score

| What | 50 songs of E07 (68,580 notes) | 4 album songs (12,866) |
|---|---|---|
| Notes missing, added, or started elsewhere | 0 | 0 |
| Length moved to the nearest 1/32 | 25,357 in 45 songs, no report item | 5,244, no report item |
| Cut at the next start of the part | 556 in 5 songs, all named | 72 in 1 song, all named |
| Key signature | wrong in 5 songs (church modes), silent | right |
| Title, part names, sounds, channels, metre, tempo | equal | equal |
| Bars as long as their metre, ties that end | all | all |
| Drawn note value is not the length | 56 notes in 4 songs, silent | 0 notes |
| Section names; chords | 227; 2,556 not written, silent | 28; 323, silent |

- Of the 81,446 notes, 50,217 keep their exact length, 30,605 change by at most half a 1/32, 624 by more. Every cut is named with the right value.
- The report's own number of changed lengths equals mine in 82 of 82 songs, and the lines of `score-check` equal my list one by one.
  So the loss is known to the program; only the item list leaves it out.
- 16 of the 16 songs that the workspace accepted among the made-up ones, and all 54 plans, gave the same score bytes by the studio export. It refused
  the other 12, rightly: double or too high note numbers, controllers out of range, an empty section.
- The force of a note can only be read from eight marks: 41,242 of 68,580 notes keep theirs. The report names this.

**Made-up songs.**

| Song | Difference | Named? |
|---|---|---|
| Notes after the last section (3 songs) | 16 notes are not in the score; ties at the end stay open | not in the report; `score-check` lists all 16; `export` prints only the open ties |
| Triplets, quintuplets, odd lengths | no tuplet is written; 688 notes of the 28 songs (536 in one song with odd starts) are drawn as another value than they last | no; `score-check` finds nothing wrong in the notation |
| Chords whose notes carry different marks | the chord gets one mark: 36 notes lose theirs, 8 get a wrong one | not in the report; `score-check` gives the number |
| Church modes and other scales | 32 more wrong signatures | no |
| Empty part; empty name; mute; tuning | part left out; name becomes the role; muted part written; no tuning | no |
| Controllers; tempo with decimals; tempo change after the end | left out or rounded | yes |

**By the standard, a moved start does not move the end.** The score writes `attack` but never `release`. The program's own reader counts the written
length. In the triplet exercise it sees 3 changed lengths and my reader 2, with other values.

### RP-318: the report items
**The 905 items of E07.** Recount from the rules of that build: equal in 50 of 50 songs (exact 95% interval 0.929 to 1).

| Kind | Items | Kind | Items |
|---|---|---|---|
| cut at the next start | 259 | drum part left out | 33 |
| same key overlaps in MIDI (whole file and variations) | 234 | key written as its nearest signature, MIDI | 15 |
| chord notes given the longest length | 208 | starts moved to 1/32 | 3 |
| force not written | 153 | | |

So 656 concern the score and 249 MIDI. The E07 comparison was MIDI against MIDI, and could not have matched the 656. The MIDI file has the old hash in 46 of
50 songs. In the other four (cinematic_northern_gate, folk_hill_country, lofi_rain_study, pop_bright_window) one melody part differs, with the same
file size; there the recount rests on slightly other notes. The old scores are gone, so the old items are explained, not confirmed in the old files.

**The items of today.** 956 in the 54 plans: 616 true in song and file, 340 true in the file only (variations). None false. In the 28 made-up songs
10 of 266 are not true: 6 count notes as written that are missing (songs with notes after the last section), 2 more of the same cause in `extremes`,
and 2 say "ends at 7681 instead of 7681", which is only empty.

### Planted failures
82 scores, 16 kinds. 15 kinds were found wherever they could be made. "Octave" was found in 81 and missed in 1: my script left the note C-1 unchanged, so
nothing was damaged. *Not planned:* the first script (70 songs) missed 6 changed key signatures and that octave. It compared counts, and the signatures
were already wrong. It was replaced by one that compares every value (now 6a6a9075206d4ee8). A second correction: my check called 7 key lines
false because the file writes Bb where the report says A#; now it compares the sound (`b_judge.py` 7246bd3771fe87d4).

### RP-490
Song: `main-03`. Script `d_490.py` f1ec6c1eb0343590 (tried on two exercises first). *Changes from the protocol:* no command makes a stored song with a chosen id, so
"the second song with the same id" is a folder copy made before the consent. "Copy moved to another folder" and a damaged consent file were added.

**(a) Consent.** The answer is the same from `consent show` and `provider select`.

| Song | Same id | Consent, same consent file | Consent, empty consent file |
|---|---|---|---|
| A, after consent | yes | yes | no |
| Folder copy, also after moving it | yes | **yes** | no |
| Backup restored; archive restored | yes | **yes** | not tried |
| Copy made before the consent | yes | no | not tried |
| Exported as a project and imported | no | no | not tried |

Without `--i-agree` nothing is recorded; a damaged file gives no consent. `docs/cli/README.md` says "a copied or archived song carries no consent". On the
same computer that is not what happens: the mark in the song is copied with it. On another computer it holds. Which one is meant is a decision for engineering.

**(b) "How did this edit change my song?"** 9 notes changed.

| Command | Says which notes | Says old and new values |
|---|---|---|
| `studio edit apply` (its own answer) | 9 of 9, by number | no |
| `studio branch diff` | no; right counts: 1 added, 1 removed, 1 moved, 6 changed | no |
| `merge` preview | 9 of 9, by number | no |
| `studio song lineage --notes` | 8 of 9 (not the removed one) | new start and key only |
| `events pair` on the two MIDI files | removed, added and moved notes with values; the other 6 as pairs of codes | for 3 of 9 |

No change gave an empty answer, and no unchanged note was named. So no single command answers the question; a person must join two of them.
The summary of `edit apply` calls a changed length "Quantize 1 note" and a changed key "Move 1 note".

**(c) Records.**
- Registry: all 11 changes were noticed, 4 of them by naming the entry; the others by "differs from a fresh build". The same file written again passes. The
  verdict is in the output (`failed`); the exit code stays 0, as documented.
- A finished bundle from which the song is taken: noticed. But a run whose song file is gone, empty, or without a note passes `selfcheck --phase post` and gets a
  bundle that verifies, though `songs/index.csv` lists the file and its hash. Existing id: MG-1899 (pending).

### Product findings
Seen twice on c1605ffea8 and once more on the newer build `check-1996e5c352` (`midigenesis.exe` f0e8f64a…50acd2a4), with the same score bytes for the first three.

| Finding | Where and command | Id |
|---|---|---|
| A church mode gets the major signature of its tonic: D dorian is printed with two sharps. The MIDI export of the same song is right and names the key | `src/export/package.cpp:235-243`; `mgl compile tests/fixtures/mgl/corpus/exercises/ex12_counterpoint.mgl --seed 20261203 --out F.mid --project F.mgproj`, `export F.mgproj --dir D --no-audio` | none found |
| A note after the last section is left out of the score without a word. A normal edit makes one: `studio edit apply` adds it with no warning, the MIDI keeps it | `src/export/package.cpp:380`; then `studio export --format musicxml --export-report`; `score-check` does list it | none found |
| Triplets are drawn as plain eighths of another length | `src/export/package.cpp:226`; same commands with `ex05_triplets.mgl` | MG-4003, MG-4004 (pending) |
| Lengths moved to 1/32 have no item in the report | `src/export/package.cpp:476`, only starts are named | none found |
| A copied or restored song keeps its consent on the same computer; the page says it does not | `docs/cli/README.md`, "Consent"; `studio consent show --project COPY` | none found |

"None found" is a word search in the names, scope and acceptance of the pending ids of main's ledger, not a full reading.

### Not checked
How a notation program shows these scores; validity against the standard's schema file; `--chord-symbols`, licence and AI marks; mock provider calls (nothing was sent);
the studio window; the chart commands' edit trace; other seeds; E07's deleted files. RP-397's page has more on `branch diff`.

### Sentences in the papers
- `docs/lab/paper/technical-report.md:2125`. Old: "and MusicXML export losses are listed (manuscript Section 3.8)." New: "and MusicXML export losses are listed in part
  (manuscript Section 3.8): church-mode key signatures and notes after the last section are lost without a notice (exploratory check, later build c1605ffea8)."
- `docs/lab/paper/manuscript.md:1092` (E07). Nothing is contradicted. Proposed addition: "The 905 items in E07's export reports were later explained by kind: 656 concern the
  MusicXML score, which E07 did not measure, and 249 the MIDI files (exploratory)."
