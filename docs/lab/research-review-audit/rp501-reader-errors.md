# RP-501: how often are the key, metre and tempo readers wrong on our own songs?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song is better than
another, and nothing was listened to. RP-403 and E52 are not touched: E52 stays not_run. The part up to "Results" was
written before the first result on a real song (2026-12-22, EST).

## Question

1. Which checks of a request are decided exactly, and which rest on a reader that can be wrong?
2. How often does each reader give another key, metre or tempo than the plan states, and is the reader told the answer?
3. How large is that error beside the adherence gaps in the papers?

## Programs and inputs

- Drop `build-proto-a9fe87a1e0` (source a9fe87a1e0, not gated). Copies checked against its SHA256SUMS. `midigenesis.exe`
  `6bb82e9b845e34388f433646a1eebac745e00b8ff427fe6e361e98ca564517d8`, `midigenesis_ws.exe`
  `1de19ec2948aa868e56053ba4ee17fe51eb1680280fc5b95ad1533b63e55c043`. All file:line below are for that source.
- The 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` and the 4 plans `tests/fixtures/album/*.mgl`, as in a9fe87a1e0. Their
  hash list has sha256 `3ede23b64a0db409762a0e846e1008fdccef2009733f6413f3eb3890099a3b6d`.
- Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-10/`. One program at a time, 120 s limit, batches of about a minute, none
  while the QUIET file exists or while four research programs run.

## What was known before the run

- Read from the source: the key reader compares the time per pitch class with fixed major and minor profiles
  (`src/analysis/key_estimate.cpp:86-124`). It can only answer major or minor. **There is no metre or tempo reader.** Both are
  taken from the events in the file (`src/midi/smf.cpp:711-733`), and a file without them counts as 120 and 4/4.
  I therefore expect no tempo or metre error; that would show that the file carries the plan's values, not that a reader hears
  them.
- main-01 is read in its stated key at seed 1, because a product test needs it (`tests/cli/studio/adherence/r6_studio_adherence.cmake`).
  I had seen no key result for the other 27 songs.
- No plan changes key. Two state a mode for which the reader has no profile: main-06 (A mixolydian) and main-11 (E dorian).
  They are reported apart. **26 songs count for key, 28 for tempo and metre.**
- Many of these plans ignore the seed (rp629-repair-vs-fresh-2.md), so the 10 files of a song are not 10 cases.

## Part 1, by reading

There is no single registry of constraint checks. I count the checks that compare a song with something a brief, a plan or a
person asked for: prompt items, structure items, located findings, the two parts of the adherence report, the brief form
check, the located limits and the form specialist's constraints. Left out: theory rules, hook candidate checks and chart
diagnostics, because nobody asks for them in a brief. Each check gets one label: **surface** (decided exactly from the notes, or from
a declaration in the file) or **analysis-dependent** (rests on a reader or a similarity threshold). For surface I also say whether it reads
notes or a declaration, because a declaration is not music. The labels are committed as a table before the draw. Then
`random.Random(501).sample(rows, 10)` picks ten rows, and I read their code again without looking at the label.

## Part 2, by runs

1. Each plan is compiled to MIDI at seeds 1 to 10: `midigenesis mgl compile PLAN --out F.mid --seed N` (280 files).
2. Readers: `midigenesis_ws studio theory key --batch --inputs LIST --mode MODE --estimator E` as **notes, kk** (notes_only, kk; the one
   that decides adherence), **notes, temperley**, and **shipped, kk** (also reads the last chord if the file has a chord map).
   `studio adherence --plan PLAN --score F.mid` gives the **key verdict**, the tempo and the metre.
3. A file is right when the answer is the stated one: same tonic and same mode, no tie; tempo within 0.01; metre equal. A tie
   is "undecided" and not right. **A song is right when at least 6 of its 10 files are.** Songs whose files disagree are listed.
4. Result per reader: right songs of 26 (or 28) with an exact 95% Clopper-Pearson interval. The interval treats the songs as
   independent. They are not quite: one author wrote them, and some share patterns.
5. Kinds of error: fifth (same mode, tonic 5 or 7 semitones away), relative, parallel, other, undecided.
6. **No pass line.** The older protocol asked for a lower end of at least 0.90. With 26 songs even 26 right gives 0.868, so that rule
   could never be met. The answer is the error and its interval.
7. A wrong answer can be the song's fault. For every song I give the share of note time inside the stated scale and inside the read
   key's scale, and the reader's lead over its second choice. I do not decide who is right.
8. Baseline: the answer "C major, 120, 4/4" for every song.
9. Secondary, seed 1 only: `theory key --sections`, the share of sections read in the stated key. A section may truly lean to another
   key, so this is a description and not an error rate.

**Is the reader told?** For each song at seed 1: *removed* (key, tempo and metre events taken out), *replaced* (key signature one
fifth up, tempo 97, metre 5/4), *unnamed* (all names, texts, markers and programs taken out), and the project file, which
holds the chord map. Told means that the answer changes. If a key answer changes in "removed" or "replaced", the
main result is given for files without the statement as well.

**Checks and planted failures**

- One song moved up by a fifth with its stated key unchanged must count as wrong, class "fifth", and as not met; rewritten but unmoved
  it must stay right. This is done for all 28 songs: each answer must move up by a fifth.
- My own MIDI parser must find one tempo and one metre event per file, as stated. My own key estimate, written from the
  published method, must give the product's key in every file; a difference is explained before any result is used.
- Everything is run a second time in a new folder. A difference voids the result until it is explained.

## Part 3

For each adherence figure in the papers that rests on the key reader: file:line, the gap, how many briefs it rests on, and the
reader's error with its interval. The RP-031 songs are not read here. Our 26 songs are other songs, written by another route, so the
error found here is only a rough guide for them.

## Changes from the older protocol (R3 in rp-loop-e.md)

1. 28 committed plans at 10 seeds instead of 240 preset songs: the brief asks for it, and their keys were chosen by a person or a
   seeded draw of briefs. The clusters are 26 songs, not 120 pairs, so the interval is wider.
2. The independent theory oracle is replaced by my own estimate of the same method. It checks the arithmetic, not the method.
3. The check with a key one semitone away is replaced by the song moved by a fifth, which is harder to notice.

**Scripts,** tried on two made-up plans only (work folder): `common.py`
`28d6a4a4aa50801b729bac29d2be7544990e124f8cbb6667030cd1343dd5ab3c`, `steps.py`
`149f7ff37eee5b91e0eccfb26e9b9e7fc1e55640da9e6a3e6b838ee6fe1c3de9`, `analyse.py`
`f8c7b0a1e411082ccbf3bdd210fdd33801926425c0e4853e497103c582761b18`, `plant.py`
`43706013ac9c74f41e6d65f98f17571518ce7b0ada1acfffd3aec52180621258`. On made-up plan A (C major, chords C F G C) every answer was right,
and moved up a fifth it was wrong with class "fifth". Plan B has the same notes but states A minor: it was wrong with class
"relative". `plant.py` checks every error class, four known intervals and the file edits.

## Results

2026-12-22, 16:34 to 16:47 EST. No program failed. The second run gave the same: 896 files compared, 0 differ, every key answer equal.

### Part 1: 56 checks, 49 surface, 7 analysis-dependent

Table with file:line: `rp501-check-labels.tsv`. The ten rows drawn at random kept their labels, but I did both looks myself.

- **Analysis-dependent: 7.** Four rest on the key reader: the prompt's key, a section's key estimate, the finding `key.mismatch` and the
  song's key against the plan. Three rest on a similarity threshold: return, contrast and development.
- **Surface: 49.** 9 read the notes, 15 read notes and a declaration, and 25 read only a declaration. Those 25 say that a file or a plan
  *states* the right thing. The climax constraint is one: it compares the declared energy of the sections, not the music.

### Part 2: the key reader disagrees with the plan in 4 of 26 songs

| Reader | Right, of 26 songs | 95% interval | Songs read otherwise |
| --- | --- | --- | --- |
| Key: notes, kk (decides adherence) | **22** (0.846) | 0.651 to 0.956 | main-10, 16, 18, 23 |
| Key: shipped, kk; and the key verdict "met" | 22 each | 0.651 to 0.956 | the same |
| Key: notes, temperley | 19 (0.731) | 0.522 to 0.884 | the same and album 02, album 03, main-05 |
| Tempo, from the file; metre, from the file | 28 of 28 each | 0.877 to 1.000 | none |
| Baseline: C major / 120 / 4/4 | 1 of 26 / 1 of 28 / **19 of 28** | 0.001 to 0.196 / 0.001 to 0.183 / 0.476 to 0.841 | |

**So the share of wrong key answers is 0.154 (95% interval 0.044 to 0.349).** In every song all 10 files got the same answer.

| Song | Stated | Read | Kind | Lead over second choice | Chords of the plan |
| --- | --- | --- | --- | --- | --- |
| main-10 | A minor | E minor | fifth | 0.021 | Am C G Am |
| main-16 | F minor | Ab major | relative | 0.223 | Fm Db Ab Eb |
| main-18 | D minor | F major | relative | 0.152 | Dm Bb F C |
| main-23 | Bb major | F major | fifth | 0.281 | Bb F Gm F |

- Two fifths, two relatives, no parallel, no other, no tie. Temperley: five relatives, one fifth, one other.
- In all four songs every pitched note lies inside both scales, so the notes allow both readings. "Wrong" means "not what the plan states".
- **The reader's lead gives no warning:** in three of the four it is larger than in several songs read right (lowest: 0.050).
- **The two modal songs always fail.** main-06 (A mixolydian) is read as A major, main-11 (E dorian) as E minor. The verdict is
  "violated" in all 20 files. By the code it can never be "met" for mixolydian, dorian, phrygian, lydian or locrian: it asks for
  the same tonic and the same scale, and the reader offers only major and minor (`adherence_instrument.cpp:649-654`).
- Sections (seed 1): 102 of 133 are read in the song's stated key; in 17 of 26 songs all are. Not planned: 3 of 12 minor and 1 of 14 major songs were read otherwise; both relative errors go from minor to major. Too few to call a lean.

**Is the reader told? Key: no. Tempo and metre: yes, that is all there is.**

- With the key, tempo and metre events removed or replaced, or without names and programs, all three key readers gave the same answer in
  28 of 28 songs. The main result therefore stands for files without the statement.
- One exception: "shipped" uses the plan's last chord and reads the project file of main-10 as C major. Notes-only: 28 of 28 unchanged.
- Without the events, tempo is 120 and metre 4/4 for every song; with wrong events (97, 5/4) those are the answer, 28 of 28. So "28 of
  28" says that the file carries the plan's values. **It is no evidence that the music sounds in that tempo or metre.**

**Planted failures.** Moved up a fifth, all 28 answers moved up a fifth for each reader; the 22 songs read right before became wrong with class
"fifth", and their verdict became "violated". Saved again but unmoved, all stayed the same. My parser found one tempo and one metre
event, as stated, in 280 of 280 files. My own key estimate gave the product's key in 280 of 280.

**Not planned: a later change is missed by some checks.** Made-up plan A with 160 and 4/4 from bar 5: `studio adherence` and the prompt
items still pass tempo and metre, because they read only the first event; `--findings` on the same file reports both as violated.

### Part 3: the reader's error beside the figures in the papers

The estimate is the same in the evidence build 3190b5597 (the diff of `key_estimate.cpp` only adds text and stored scores).

| Figure | Gap | What it rests on | Beside a reader error of 0.154 (0.044 to 0.349) |
| --- | --- | --- | --- |
| RP-031, C against A, `manuscript.md:1260-1265` | shift 0.5 | in all 16 briefs where C was higher, A had no accepted plan | the reader cannot explain it |
| RP-031, C against B, `:1280-1284` | shift 1.0 | B had no accepted plan at all | the reader cannot explain it |
| RP-031, C against D, `:1267-1278` | shift 0.0; C higher in 7, lower in 3 | in 6 of the 7 D had no plan; in the 3, songs were read as the relative major | **the 3 are the kind of error found here in 2 of 12 minor songs; they are no safe evidence against C** |
| RP-031, medians of 1.000, `:1249-1253`, and Slot G's supplement rows `:1296-1307` | none | in 28 of 30 briefs one key check | a brief below 1 can be a reader error; a median of 1.000 is little affected |
| E10, `:1145` | 0.0; 3 of 24 songs differ | share of adherence fields passed, on these same 24 songs | in 6 of 24 songs the key fails from the start here (4 and the 2 modal), so it can hardly fall further |
| E65, `:1100` | 87 of 1,368 cells pass | all fields together | per-field reasons are not in the result, so the key's part is unknown |
| E17, `:1146` | 0.0 | cadences judged in one key per song, on these 24 songs | both arms use the same rule; a wrong key can hide a cadence in both |

X2 and X8 score the *declared* key and are not touched. **Default hits:** "4/4" is right in 19 of 28 songs without any reading.

## What this means

- One "violated" key verdict is not enough to call a song a failure: about one song in six was read otherwise. Print the error beside every key figure.
- RP-501's three clauses now have an answer (labels, errors beside the gaps, default hits); the lead decides. RP-403 and RP-452 stay
  open: labelled passages with an independent key check were not used here.

## For engineering (no edit made)

1. **A modal request can never be met** (`adherence_instrument.cpp:649-654`, a hard failure in `findings.cpp:142`). Known and pending: MG-2042
   AC-2. New: `docs/lab/engineering/rounds/round6/contracts/adherence.md:53-55` still describes the older rule without the tonic. `midigenesis_ws studio adherence --plan main-11.mgl --score main-11.1.mid --json`.
2. **A relative key is a hard mismatch.** Known and pending: MG-2192 AC-1. Two cases here: main-16 and main-18.
3. **Only the first tempo and metre are judged** (`analysis.cpp:598-599,623`). Known and pending: MG-2000 AC-1.

## Papers: sentences to change (not edited)

- `technical-report.md:1831`. Old: "Its accuracy is unmeasured, so the scored key remains the declared key." Proposed: "On 26 of our own
  later plans it named the stated key in 22 (95% interval 0.651 to 0.956); the scored key remains the declared key." The same at `:666`.
- `manuscript.md:1650`. Old: "so an error there enters every arm." Proposed addition: "On 26 other songs of ours it named another key than the
  plan in 4 (0.154, 95% interval 0.044 to 0.349), each time the relative key or a fifth away."
- No sentence in `manuscript.md` is contradicted. The two in the technical report are out of date.

## Not checked

- Whether the reader or the song is at fault in the four songs. That needs a listener or labelled passages.
- The RP-031 songs. The 24 plans come from a Claude Code session, the 4 album plans are fixtures; other music may give another error.
- The evidence build was not run; its estimate was compared by reading the diff.
- Songs that change key (none here), the chord and section readers, the form thresholds, and whether my list of 56 is complete.

`later.py` (the try with a later change) was written after the results:
`b20716ba2b9dc0d7e7c6f9cee60271bbb1ffd8164b0109dab107ff718c95a7dd`. No rule was changed after a result.
