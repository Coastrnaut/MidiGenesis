# RP-213: nine simple relations between a song and a changed copy of it

Protocol written 2026-12-22, 18:09 EST, before any relation was tried on a song named below. Exploratory: no registered entry, no claim changes.
Offline, 0 USD, no model. Nothing was listened to. R08, R10 and R12 are done (`rp543-rp213-stale-edits-and-relations.md`, part B). This page takes the nine others.

**Question.** A song is changed in a way that should not matter to a measure (or should matter in a known way). Does the measure do what its own definition says?

**Program.** Copy of `build-proto-37b6567bed/bin/` (53 files, all equal to its SHA256SUMS). `midigenesis_ws.exe` `84758f11feda6888039150aaae7bf6fba3e32aeec93e27e2a9405c230f236e2c`.
Source files are named at 37b6567bed. The program names commit ba5b5a29ad for itself; `src` and `include` are equal in both.
**Songs.** The 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` at seed 1 and the 4 plans of `tests/fixtures/album` at seed 7001: 28 songs. Hash list `inputs.sha256`:
`d68ae53a1d642ae809b2909c9ab7224b1a4d650a00c3dd17c81a883868e6a94d`. The case is the song.
**Work folder** `C:/GIT/MidiGenesis-tmp/research-r/runs-18/`. Scripts (sha256, first 16 digits): `lib18.py` 260ce537f10dd29d, `expect.py` 5af0794d0a6a56c5, `build.py` 110cb4635e0dbdd2, `score.py`
89df9f9f5ca39f4a, `judge.py` 6fa5a416ff09f824, `r09.py` 500de9725a2c9cc7, `selftest.py` e7f96cca85d35ee9, `compare.py` 5487995d8deef41f. Every command goes to `commands.jsonl`.

**Commands.** `midigenesis_ws studio snapshot --input PLAN --seed S --format mgproj|mid --out F` makes the song. A script changes a copy. `midigenesis_ws studio metrics batch --list L --all --jobs 2 --out T`
gives all 153 measures of every file. R09: `studio run --script` with `lock add`, `part alternatives` and `proposals accept`. About 790 files per run.

## The relations

"Project" changes the stored song (roles, chords and sections stay known). "File" changes the exported MIDI file, so the MIDI reader is tested too.

| Relation | What the script does | Way |
| --- | --- | --- |
| R01 loudness | every loudness halved. First all are made even (2 to 126), so that halving rounds nothing; the even song is the base | project |
| R02 order in a tick | notes of a part that start together are stored in the reverse order | project, file |
| R03 960 ticks | 960 ticks per quarter instead of 480, all times doubled | project, file |
| R04 one-track file | all tracks of the exported file joined into a format 0 file; part names fall away | file |
| R05 mirrored pitch | every pitch p of a pitched part becomes 2t - p, t a tonic; the notes of each chord and its root too | project |
| R06 backwards | everything is mirrored in time: notes, chords, sections | project |
| R07 empty track | one part without notes is added: at the end as a pad; or first as a lead; in the file as a track with only a name | project, file |
| R09 new bars beside locks | every Lead part is locked, then the program writes three new versions of four bars of another part; the first is accepted | program |
| R11 section twice | a copy of the last section, with its chords, is put after the end | project |

## What each measure must do

The full list, 153 measures by 8 relations, is `rp213-nine-relations-expected.tsv` beside this page. It was written from the formulas of the registry (`docs/metrics/metric-registry.json` at 37b6567bed).

| | Must stay equal | Must change in a stated way | Equal only if the song meets a condition | Not decided |
| --- | --- | --- | --- | --- |
| R01 | 141 | 7 | 0 | 5 |
| R02, R03 | 146 | 0 | 0 | 7 (sound) |
| R04 | 139 | 0 | 0 | 14 |
| R05 | 79 | 1 | 44 | 29 |
| R06 | 26 | 0 | 20 | 107 |
| R07 | 144 | 1 | 0 | 8 |
| R11 | 7 | 26, by a limit or an exact value | 0 | 120 |

Reasons, by group (the short codes of the list are in brackets):
- **Not decided** [?]: the formula reads something that the change moves, and does not say how far. For all but R01 the 7 sound measures are here: the order of adding and the place of a sample may move a last digit.
- **R01.** Measures without loudness stay. Correlations and shares of variance have no scale, so they stay. The two loudness spans halve [half]. The two accent measures are 0.5 + d/64, so their distance from 0.5
  halves [acc]. Sound level, peak and clipping may not rise [down].
- **R04.** Names and the order of parts are lost. So measures that use a name, or the order of parts when two are equal, are not decided.
- **R05.** Sizes of steps, overlaps, distinct pitches and chord membership stay; the root stays the tonic when it was. Measures of the scale, of octaves, of "the lowest" or "the leading note" are not decided.
  The melody is "the top note per start", so melody measures count only if the joined Lead line has one note per start [M], or each Lead [V], or each part [P]. Pitch against loudness changes its sign: v becomes 1 - v [negM].
- **R06.** A start becomes an end, so all measures of starts are not decided. Counts of steps in a melody count only if its notes also end in strict order [S, SV, SP].
- **R07.** Parts with notes / all parts becomes v * n / (n + 1) [cov]. `density_balance` says "across pitched tracks"; whether an empty one counts is not said.
- **R11, the error limits.** For a mean or a share over items, the copied items have the weight w = (weight of the last section) / (old weight + that weight). Their own value lies between 0 and 1, so the new value lies between
  v - w*v and v + w*(1 - v). The items are: note time [dur, lead], notes [all, micro], notes on the beat [beat, strong], time under chords [over], sections [sec, cad, ten], beats [empty]. Exact values: the new pair of equal
  neighbours has difference 0 [jsd, smooth] or is one more repeat [repeat]; the largest section and the spread of density are worked out again [form, contrast, bars], and only if my own sum gives the base value. All other
  measures are left out, because I derived no limit. A song counts only if nothing starts after or rings past the last section.

**Rules.** Equal means within 1e-9. A measure that was known and becomes unknown, or the other way, is a violation and is listed apart. *Pass* of a measure under a relation: no violation in any song where it is decided.
*R09, pass:* all notes of the locked parts (number, start, length, pitch, loudness, lock) are the same in the three proposals and after accepting; new bars for a locked part are refused. Also counted: did the new bars differ
at all, and is everything else the same?

**Planted failures.** (1) Every changed song is also damaged (pitch, start, loudness, chords, sections, tempo, motif marks, a part emptied, two silent bars). A measure that shows a violation in no damaged song is **void** for that relation: its pass says
nothing. (2) On the album songs, the older protocol's small controls (one pitch, one tick, tempo doubled, one channel deleted, and so on) and a random remap of pitches: how many measures notice? R09: one locked note is changed afterwards and must be found.

**Changes from the older protocol** (`after-t6/rp213-metamorphic-residue.md` and its three notes): 28 songs at one seed, not 4 songs at 3 seeds plus 200 made ones, so no bound on a rate; R01 starts from even loudness; R05 also mirrors the chords;
R07 adds a lead and a file version; one joint damage replaces the class controls; R03's old control (tempo doubled) cannot be seen by most measures, because hardly any reads the tempo. "Engines", "analyzers" and the catalogue reader are not covered.

**Known before the run.** On a made-up song (`try/made.mgl`) the scripts ran and no violation came up. Undoing each change gave the song back; the project keeps a reversed order of notes when it is loaded, the MIDI reader sorts it. One
album song was scored unchanged to learn the table. From reading: `expression.articulation_variety` sorts notes by start only (`src/analysis/analysis.cpp:582`), so R02 may break it. A part made while the plan is attached is refused (MG-4112), so R09
detaches the plan first with a change and its undoing.

**Runs.** Twice, `run1` and `run2`; every value, status and R09 hash must be equal. A difference voids the result until it is explained. The nine relations are a list, not a sample: no rate over them.

# Results (both runs 18:10 to 18:36 EST, written 18:38 EST)

Both runs gave the same answers: 792 files, every value and status equal; R09 equal in 28 songs. All 28 songs could be used in every relation. No measure became known or unknown where that was decided.

| Relation | Measures decided and known somewhere | Checks (song x measure) | Violations | Void: damage never seen |
| --- | --- | --- | --- | --- |
| R01 loudness | 147 | 3,979 | 0 | sound level, peak, clipping |
| R02 order in a tick, project / file | 145 / 125 | 3,923 / 3,314 | 0 / 0 | none / `instrumentation_coverage`, `dynamic_arc_fit`, `energy_arc_fit` |
| R03 960 ticks, project / file | 145 / 125 | 3,923 / 3,314 | 0 / 0 | none / the same three |
| R04 one-track file | 119 | 3,178 | 0 | the same three |
| R05 mirrored pitch | 124 | 3,273 | **25**, in 2 measures | none |
| R06 backwards | 45 | 1,225 | 0 | none |
| R07 empty track: pad / lead / file | 144 / 144 / 123 | 3,895 / 3,895 / 3,258 | 0 / 0 / 0 | none / none / the two arc fits |
| R11 section twice | 33 | 883 | 0 | `empty_beat_rate` |

| R09 new bars beside locks | |
| --- | --- |
| Locked notes the same in all proposals (44 different ones) and after accepting | 28 of 28 songs |
| Everything outside the four bars the same | 28 of 28 |
| The new bars differ from the old ones | 28 of 28 |
| New bars for a locked part refused (`ws.service.locked`), song unchanged | 28 of 28 |
| The changed locked note was found | 28 of 28 |

- For one measure and one relation, 0 of 28 songs gives a 95% interval of 0 to 0.123, for songs like these only. The checks of one song hang together, so no interval is given for the sums.
- The program offered fewer than three versions in 20 songs (one each); it made 44 in all.
- `tension.curve_correlation` is unknown in all songs; the file ways also lack the 20 measures that need chords, motifs or planned energy. Nothing is said about them.
- Conditions: the joined Lead has one note per start in 27 songs (not main-22), each pitched part in 10, two equal middle pitches in 9.
- **Older small controls** (album, measures that noticed): one pitch 40 to 45; one tick 16 to 27; one channel deleted 56 to 69; every second note +1 50 to 54; one step doubled 17 to 23; one note in the empty track 41 to 47;
  copy 7 semitones higher 7 to 10 (of 33); pitch remap (NC1) 61 to 71. **Tempo doubled: 0 in all four songs.** As said before the run, no decided measure noticed it, so that old control proves nothing for R03; the joint damage does.

## The violations

**1. `voice.parallel_perfect_rate_v2` depends on the order of the parts in the file.** R05 broke it in 8 of the 10 songs where it was decided (0.444 to 0.975). My first thought, notes that ring into the next start, was wrong: without such notes the same 8 broke
(not planned, `extra.py`). The cause is `src/analysis/metric_versioned.cpp:116`: the interval is (later part - earlier part) mod 12, not higher - lower. When the later part lies below, a fifth counts as a fourth and a fourth as a fifth.
Not planned, `extra2.py`: with only the parts in reverse order, the value changes in **15 of 28 songs** (95% interval 0.339 to 0.725), for example 04_first_light 0.130 to 0, main-06 0.039 to 0.157. The program declares this measure
free of the order (`metric_relations_data.cpp:312`, `ord`). The first version sorts its pitches and did not change. Smallest files, two parts with two notes each:

| Part 1 | Part 2 | Truth | v2 | Version 1 |
| --- | --- | --- | --- | --- |
| 60 62 | 53 55 | parallel fifths | **0** | 1 |
| 53 55 | 60 62 | parallel fifths | 1 | 1 |
| 60 62 | 55 57 | parallel fourths | **1** | 0 |
| 55 57 | 60 62 | parallel fourths | 0 | 0 |

**2. `arrangement.role_separation` does not take the median.** R05 broke it in 17 of 28 songs (0.406 to 0.785), by 0.004 to 0.111. With an even number of notes the program takes the upper of the two middle pitches (`src/analysis/analysis.cpp:472`); the
registry says "median pitch". With an odd number in every part (not planned) 0 of 28 broke. Smallest file: part 1 has 60 and 64, part 2 has 48; the median gives 14 / 24 = 0.583, the program 0.667.

## Two faults that the planned rules did not count (not planned, both by run)

**3. `expression.articulation_variety` depends on how a chord is stored.** R02 did not break it, because in all 28 songs notes that start together have one length. After giving them different lengths, reversing their order changed the value in 18 of 18
songs that have chords, by up to 0.81. `src/analysis/analysis.cpp:582` sorts by start only, so the last stored note of a chord decides. Smallest file: five notes, a chord of 60 (a quarter) and 64 (an eighth), then three quarters: 0.566 or 0.
MIDI files are not hit, because the reader sorts them.

**4. An empty part changes measures.** `arrangement.density_balance` fell in 25 of 28 songs, by up to 0.39; in the other 3 it was 0 already. The registry does not say whether an empty part counts, so this was "not decided". The MIDI reader drops an empty
part, so a project and its own MIDI file then differ. Smallest file: two parts of four notes each: 1.0; with an empty third part 0.293 (`analysis.cpp:476`). `role_separation`, beside it, skips empty parts.
The preview sound changes too (peak by up to 0.022 of its scale), because the number of parts sets the place left or right of every part (`src/export/audio.cpp:81`).

Command for all small files: `midigenesis.exe analyze FILE --all`. Files: `run1/extra2/fifth-high-first.mgproj` (366125a5b21a2a48), `fourth-high-first.mgproj` (f2e4bca27a76836c), `run1/extra/tiny-median.mgproj` (3fe7bc7b7b489351), `tiny-order.mgproj`
(74178501aa0ce48f) and `tiny-order.R02.mgproj`, `tiny-empty.mgproj` (27c8f82b1c6e18a3) and `tiny-empty.R07.mgproj`. Extra scripts: `extra.py` 2d01334817a51bb6, `extra2.py` 9a2f63b4be6b79bd; each ran twice with the same answer.

**Open ids** (word search in main's ledger, 4,160 items, 18:32 EST): none found for 1 to 4. Near: MG-2063 (passed) made v2; MG-2158 and MG-2407 are about octave doubling; MG-3962 is about "unknown" with nothing to measure; MG-2258 AC-2 asks that the
preview does not depend on the order of parts, but does not name empty ones.

**Seen where nothing was decided.** Sound measures moved at 960 ticks by up to 0.018 (crest factor, 21 songs); cause not checked, a sample's rounding is likely. In the one-track file `timing_deviation` changed in main-11 (order of parts) and
`kick_bass_alignment_v2` in main-18 (part names lost): both as the definitions allow.

## Sentences in the papers

No sentence is contradicted. Three can be made more exact:
- `manuscript.md:1113-1115` and `technical-report.md:1544-1546` list six measures that failed under velocity scaling (E41). Proposed addition: "When loudness is halved without any rounding, all six do what their formulas say in every one of 28 songs where they are known (RP-213; two are known in 23 and 22). That points
  to rounding, but E41's own cases were not run again."
- `technical-report.md:1069` and `manuscript.md:758-760` (accent alignment, velocity): the formula predicts the size of the change; RP-213 found it exact on 28 songs.
- `manuscript.md:1801-1802` ("Only 8 of the 124 metrics ... have any construct evidence"). Proposed addition: "On a later build 153 measures were also held against nine simple changes of a song (RP-213): two broke their own definition. This tests
  the arithmetic, not whether a measure means what its name says."

## What stays open

- Engines, analyzers and the catalogue reader under R02 to R07 (in the older list); other seeds; songs with a key change, a tempo change, two metres or controllers (none of the 28 has one).
- R06 decides 45 measures and R11 only 33: the others have no expectation that I could derive. "Not decided" is no pass.
- R04 used my own one-track file. The program's own writer (`export --format-0`) was not run.
- R09 tried one place per song and one kind of command; more kinds are in `rp397-rp399-rp679-edits-and-diff.md`.
- How much fault 2 moves a score was not measured. From reading only (word search in `src/`): `role_separation` has a weight in a combined score (`analysis.cpp:712`) and is read by the chart (`chart_analysis.cpp:389`) and by the
  suggestions (`src/cli/suggest.cpp:118`). `parallel_perfect_rate_v2` is named only in its own definition and its list of relations.
