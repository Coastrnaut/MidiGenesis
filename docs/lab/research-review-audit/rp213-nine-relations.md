# RP-213: nine simple relations between a song and a changed copy of it

Protocol written 2026-12-22, 18:12 EST, before any relation was tried on a song named below. Exploratory: no registered entry, no claim changes.
Offline, 0 USD, no model. Nothing was listened to. R08, R10 and R12 are done (`rp543-rp213-stale-edits-and-relations.md`, part B). This page takes the nine others.

**Question.** A song is changed in a way that should not matter to a measure (or should matter in a known way). Does the measure do what its own definition says?

**Program.** Copy of `build-proto-37b6567bed/bin/` (53 files, all equal to its SHA256SUMS). `midigenesis_ws.exe` `84758f11feda6888039150aaae7bf6fba3e32aeec93e27e2a9405c230f236e2c`.
Source files are named at 37b6567bed. The program names commit ba5b5a29ad for itself; `src` and `include` are equal in both.
**Songs.** The 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` at seed 1 and the 4 plans of `tests/fixtures/album` at seed 7001: 28 songs. Hash list `inputs.sha256`:
`d68ae53a1d642ae809b2909c9ab7224b1a4d650a00c3dd17c81a883868e6a94d`. The case is the song.
**Work folder** `C:/GIT/MidiGenesis-tmp/research-r/runs-18/`. Scripts (sha256, first 16 digits): `lib18.py` 260ce537f10dd29d, `expect.py` 5af0794d0a6a56c5, `build.py` 110cb4635e0dbdd2, `score.py`
89df9f9f5ca39f4a, `judge.py` 6fa5a416ff09f824, `r09.py` 500de9725a2c9cc7, `selftest.py` e7f96cca85d35ee9, `compare.py` 5487995d8deef41f. Every command goes to `commands.jsonl`.

**Commands.** `midigenesis_ws studio snapshot --input PLAN --seed S --format mgproj|mid --out F` makes the song. A script changes a copy. `midigenesis_ws studio metrics batch --list L --all --jobs 2 --out T`
gives all 153 measures of every file. R09: `studio run --script` with `lock add`, `part alternatives` and `proposals accept`. About 1,040 files per run.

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
