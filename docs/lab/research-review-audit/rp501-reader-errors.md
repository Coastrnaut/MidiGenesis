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
