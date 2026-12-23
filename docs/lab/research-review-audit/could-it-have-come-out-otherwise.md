# Could each result have come out otherwise?

Group R87, 2026-12-23. Exploratory. No registered outcome is computed again here, and no paper is changed.
The plan (section 6) was committed at 06:38 EST, before any unit was counted. "Ran", "read" and "inferred" say how a statement is known.
Script and output: `could-it-have-come-out-otherwise.py` and `could-it-have-come-out-otherwise-output.txt`, beside this page.

## 1. Answer in brief

- **All six entries that met their criterion could have failed.** For each, one changed copy of the data fails the registered rule (section 3). None is an E50.
- **But three of them could fail much less easily than their numbers suggest, and no paper says it:**
  - **E04.** All 28 kinds of planted copy (7 changes x 4 sizes) lie inside what the motif finder allows. Only a program fault could give a miss. And the limit of 0.8 is so
    low that a finder that misses one of the seven changes completely still meets it. This is not only theory: the second detector in the same run found none of the 96 inner-voice copies. It would have met the same limit
    (574 of 670, 0.857).
  - **E47.** The critic cannot see one of the six planted faults (register collision). It beats the random locator in that class anyway, by 0.113. That is as much as over all classes (0.104).
    So beating the random locator does not show that the critic found the fault. The comparison with the song before the fault does: the critic names the planted places more often in 18 songs and less often in none.
  - **E08.** 203 of the 595 kills came before the earliest moment at which a new version was ever found stored. In 163 more the new version was already stored. How many kills hit the write is not known.
- **E02's score reads less than its name says.** It counts how many notes each channel starts in each bar. It reads no pitch and no rhythm. So the arm without REGISTER could not differ (24 of 24 songs equal).
- **E10's guard did nothing.** With the guard on and off, the search wrote the same file in 72 of 72 cases. Of its five adherence checks only the key ever moved.
- **E03's 22 good swing values are one measurement.** The added test track gives the same swing curve in all 22 songs.

## 2. All entries

"Could differ" counts the units in which the two sides could differ, or in which the check could fail. "In a paper?" means before the pairs of section 4.

### 2.1 The six entries that met their criterion and carry a reason

| Entry | Units counted | Units that could differ or fail | How known | In a paper? | Weakens the outcome? |
|---|---|---|---|---|---|
| E02 | 24 songs (x 5 seeds) | 24, but in one direction only: the flat plan has one segment in 24 of 24 songs and scores 0. The five seeds give the same score in 120 of 120 cells, so they add nothing. In 3 songs the full plan shows one segment too | ran; rule read | the floor: yes, `manuscript.md` 1140, "The flat plan can only score 0". What the score reads, and the seeds: no | Not the outcome. It narrows the name: "form adherence" is a count of notes per channel and bar |
| E04 | 670 copies | 670 by a program fault, 0 by a copy that is too hard | grid and tolerances read, scores ran | in part, 1142: "Changes inside the tolerances it declares" | Yes, as evidence. The limit 0.8 lets one of the seven changes be missed completely |
| E05 | 600 plans | 600, but they are 471 different texts and 12 ways through the checker | ran | yes, 1143: "471 distinct texts", "12 named classes" | No. One missing check (50 passes) fails the rule; at most 20 passes are allowed |
| E06 | 300 edits | 300; 297 are different | ran | the kind: yes, 1144: "One-note edits beside a region lock only" | No. At most 21 refusals are allowed, and a limit wrong by one tick would refuse 74 |
| E08 | 1,000 histories | at most 595. Of these 203 were killed very early and 163 after the new version was stored; 229 lie between | ran; "before the write" is inferred | the 595: yes, 1145. The rest: no | Yes, as evidence for the write itself. The outcome stays: the rule asks for no loss at all |
| E47 | 283 pairs in 24 songs | 168. In 43 the critic had no finding of the right kind, so critic and random locator both score 0. In 72 its findings cover the song so fully that both score 1. In the 46 register pairs the fault itself is invisible to the critic | ran; rule read | the 163 places named before the fault: yes, 1152. The rest: no | Yes, for the comparison with the random locator. The stricter comparison supports it |

Notes on the reading of the code (RC1, 3190b5597):

- **E02** `src/analysis/structure_adherence.cpp`, `formBarVectors`: for each bar and channel, the number of notes that start. Nothing else enters.
- **E04** `transform_suite.cpp` (the planting) against `development_detector.h` and `metric_development.cpp` (the finder). Six of the seven changes keep every pitch step. The finder then accepts any transposition and any
  rhythm. It accepts one added note per note, a quarter of a beat late (the planting adds exactly that), stretches up to 4 (planted: up to 3), and fragments from 2 notes (planted: at least 2).
  In 574 of 574 such copies its score is exactly 1.0. Only fragments get lower scores (84 of 96), and a hit with any score counts.
- **E04, the registered falsifier.** If one kind of change falls below 0.5, the run adds a note, but the outcome stays "support" (`e04.cpp`, end of the analysis). The note would have been the only sign.
- **E47** The critic works with six metrics (`critic_guided.cpp`, `defaultOfflineCriticMetrics`). The table of fault kinds allows three metrics for register collision, and only `harmony.dissonance_rate` is among the six. It takes pitch distances modulo 12.
  All 534 notes moved by this fault move by whole octaves, so the value stays (inferred). The records agree: 0 of 46 pairs gained a mention, and small and large faults give the same number of findings in 23 of 23 songs.

### 2.2 Entries with a comparison that did not meet their criterion, or have none

| Entry | Units counted | Units that could differ or fail | How known | In a paper? | Weakens the outcome? |
|---|---|---|---|---|---|
| E50 (control) | 83 codes | 3 | ran | yes, 1127: "80 of its 83 codes could not change" | yes, known |
| E11 (control) | 48 pools | 0. The analysis gives one pass value per pool to all four rankers | ran; read | yes, "the rankers cannot differ by construction" | yes, known |
| E03 | 24 songs per setting | swing: 2 different curves in 24 songs (22 equal, 2 flat) | ran | the added track: yes, 1141. That it is the same everywhere: no | No, "not met" stays. The 1.0 for swing rests on one curve |
| E10 | 24 songs, 72 cases | adherence can fall through one check of five (the key; it moved in 4 cases) | ran | in part, 1146: "adherence rests on five checks" | "Not met" stays. It explains why so few songs differ |
| E10, guard on or off | 72 cases | 0 differed, the files are the same bytes. The guard never flagged a song | ran | no | A side result without information |
| E17 | 24 songs | at most the songs of the 10 pairs of files that differ | read | yes, 1147: "110 of the 120 pairs of files were identical" | known |
| E29 | 24 briefs | 0: 18 were already at the top, 6 failed only a check that lies in the plan | read | yes, 1148 | known |
| E59 | 72 controls per pattern | chord and arpeggio: 46 different files of 72 each; random notes: 69 of 72 | ran | in part, 1155: "24 lengths at 3 seeds" | No. The patterns still win everywhere |
| E09 | 24 briefs | 19: in 5 the seed changes nothing | read | yes, 1090 | no |
| E39 | 3 labels | 2: E02 has no negative difference | read | yes, 1094 | known |
| E35 | 26,400 inputs | 20,547, the invalid ones. A separate checker, written without the product's code, labels them. The other 5,853 test the opposite fault | result file read; code comment read | the 26,400: yes, 1341. The 20,547: no | No. It has no outcome |
| E44 | 480 songs | no result. In 5 of 120 cells two engine families gave the same notes; 8 of 24 songs have 12 to 16 different versions instead of 20 | ran | not needed, there is no result | - |

### 2.3 Checks already judged in `checks-that-cannot-fail.md` (read, not counted again)

| Entry | Units counted | Could not fail | In a paper since today? |
|---|---|---|---|
| E01 | 150 | 0 (covers 42 of 292 engines) | yes |
| E07 | 50 | 50 for tempo changes, 49 for metre changes | yes |
| E34 | 240 | 60, and 90 more only in part | yes |
| E36 | 131 | 13, for the notes of a locked section | yes |
| E41 | 817 held | 113 | yes |
| E42 | 5 fields | 2 fields | yes |
| E48 | 600 | two findings in one section never occur | yes |
| E49 | 40,010 | 0 (small texts only) | not applied, narrows little |
| E60 | 40 | 40, by design | yes, "as designed" |
| E64, second save | 24 songs | 24 | yes |
| E65 | 1,344 | 1,344 | yes |

No comparison to judge, because there is no result: E13, E14, E15, E26, E31, E32, E46, E51, E52, E56, E57, E58. E43 and E63 are sealed.

## 3. Would it have failed? One changed copy per entry

Each change was made to a copy in memory, and the registered rule was applied to it (ran). The rule was read in `tools/evidence/entries/`.

| Entry | Change | Result of the rule |
|---|---|---|
| E02 | only 4 songs score above 0, not 14 | p 0.0625: fails. With 7 songs it holds in its own family (0.0078) but not across the 17 tests (0.086) |
| E04 | the finder misses every inner-voice copy | mean 0.857, p below 0.0001: **still met** |
| E04 | it misses every inner-voice and every stretched copy | mean 0.713: fails |
| E05 | the checker lacks one check: 50 bad plans pass | 0.083 against 0.05: fails. The 33 refusals through an internal error would also be enough (0.055) |
| E06 | edits that end exactly where the lock starts are refused | 74 of 300, 0.247 against 0.10: fails |
| E08 | one stored version is lost | the rule asks for 0: fails |
| E47 | the critic names only the places that it named before the fault | mean -0.072, p 0.98: fails |

The last line needs care. The chance of the random locator was kept as recorded, that is, from the findings after the fault. So this copy is a little too strict on the critic.

## 4. Proposed edits

Files are in `docs/lab/paper/`. The order is by importance. No edit changes an outcome, a p value or a grade.

**1. E04, `manuscript.md`**

```text
OLD: Changes inside the tolerances it declares; **it also flags
NEW: All 28 kinds of planted copy (7 changes, 4 sizes) lie inside the tolerances it declares, so only a program fault could cause a miss; and a finder that misses one of the 7 changes completely would still have met the limit, as the second detector would (574 of 670, none of the 96 inner-voice copies); **it also flags
```

**2. E04, `technical-report.md`**

```text
OLD: Development detector: 0 of 96 inner-voice plantings.
NEW: Development detector: 0 of 96 inner-voice plantings, 574 of 670 over all (0.857), which would also have met the limit of 0.8. All 28 kinds of planting lie inside the finder's tolerances.
```

**3. E04, `experiments.md`**

```text
OLD: - E04's positives come from the project's own planting library.
NEW: - E04's positives come from the project's own planting library. All 28 kinds lie inside the finder's declared tolerances, and the limit of 0.8 would still be met if one of the 7 changes were missed completely (2026-12-23).
```

**4. E47, `manuscript.md`**

```text
OLD: register collisions gained none.
NEW: register collisions gained none, and hardly could: that fault moves notes by whole octaves, and the only metric of the critic that counts for it ignores octaves, except where two notes land on the same pitch. The critic still beat the random locator in that class (by 0.113, exploratory), so the comparison with the random locator does not by itself show that the fault was found. Compared with the song before the fault, the critic names the planted places more often in 18 songs and less often in none (exploratory). In 115 of the 283 pairs critic and random locator had to score the same.
```

**5. E47, `technical-report.md`**

```text
OLD: and in 163 before the fault.
NEW: and in 163 before the fault; register collisions (46 pairs) are almost invisible to the critic's metrics (whole octaves), yet it beats the random locator there by 0.113; in 115 pairs both had to score the same; compared with the song before the fault, the planted places are named more often in 18 songs and less often in none (exploratory).
```

**6. E47, `experiments.md`**

```text
OLD: those logs were not read (deviation 31).
NEW: those logs were not read (deviation 31). Its six metrics hardly react to the planted register collisions (whole octaves), so 46 of the 283 pairs say little about finding a fault (2026-12-23).
```

**7. E08, `manuscript.md`**

```text
OLD: in 405 the operation finished first. No power-cut arm
NEW: in 405 the operation finished first. 203 of the 595 kills came earlier than any kill after which a new version from the same kind of operation was found stored, so many of them probably hit before the write; in 163 the new version was already stored. How many hit the write itself is not known. No power-cut arm
```

**8. E08, `technical-report.md`**

```text
OLD: p 0.0025 on those (not registered) |
NEW: p 0.0025 on those (not registered); 203 of the kills came earlier than any after which a new version was found stored, 163 after it was stored, so the number that hit the write itself is not known |
```

**9. E08, `experiments.md`**

```text
OLD: - E08 kills processes; it has no power-cut arm.
NEW: - E08 kills processes; it has no power-cut arm. The run does not record how many kills hit the write itself: 203 of 595 came very early and 163 after the new version was stored (2026-12-23).
```

**10. E02, `manuscript.md`**

```text
OLD: 14 of 24 do. `FOLLOW HARMONY`
NEW: 14 of 24 do. The score reads only how many notes each channel starts in each bar, not pitch or rhythm; the five seeds gave the same score in every song. `FOLLOW HARMONY`
```

**11. E02, `technical-report.md`**

```text
OLD: and 14 of 24 full plans score above it;
NEW: and 14 of 24 full plans score above it; the score reads only the number of notes per channel and bar, so removing `REGISTER` could not change it (24 of 24 equal), and the five seeds add nothing;
```

**12. E02, `experiments.md`**

```text
OLD: there is no outside form annotation.
NEW: there is no outside form annotation. It reads only the number of notes per channel and bar, not pitch or rhythm (2026-12-23).
```

**13. E10, `manuscript.md`**

```text
OLD: and 65 of 72 cases met all of them before the search |
NEW: and 65 of 72 cases met all of them before the search; only one of the five, the key, ever differed between the arms (4 cases) |
```

**14. E10, `technical-report.md`**

```text
OLD: the smallest possible with 3 differing songs; guard not computed |
NEW: the smallest possible with 3 differing songs; interpretation guard not computed; of the five adherence checks only the key ever differed between the arms (4 of 72 cases); with the search's own guard on or off the song files are the same in 72 of 72 cases |
```

**15. E03, `manuscript.md`**

```text
OLD: Swing was measured on a test track added to each song,
NEW: Swing was measured on a test track added to each song (it gave the same values in all 22 songs that are not in 6/8, so these are one measurement, not 22),
```

**16. E03, `technical-report.md`**

```text
OLD: swing was measured on an added test track in all songs,
NEW: swing was measured on an added test track in all songs, with the same values in the 22 songs that are not in 6/8,
```

**17. E59, `manuscript.md`**

```text
OLD: The 72 controls are 24 lengths at 3 seeds but
NEW: The 72 controls are 24 lengths at 3 seeds (for the chord and the arpeggio pattern only 46 different files each) but
```

**18. E59, `technical-report.md`**

```text
OLD: The 72 controls are 24 lengths at 3 seeds but
NEW: The 72 controls are 24 lengths at 3 seeds (chord and arpeggio: 46 different files each) but
```

**19. E35, `manuscript.md`**

```text
OLD: (26,400 inputs on the two paths)
NEW: (26,400 inputs on the two paths, 20,547 of them invalid)
```

**20. E35, `technical-report.md`**

```text
OLD: 0 false accepts for the other 96 of 97 tools (26,400 inputs)
NEW: 0 false accepts for the other 96 of 97 tools (26,400 inputs, 20,547 of them invalid)
```

Not changed, only listed: the paragraph "Consequences fixed before the runs" (`manuscript.md` 1103) names none of the entries with a new finding here.

## 5. What could be measured next

1. **E04:** plant copies outside the tolerances (two added notes per note, a changed pitch step) and report recall by kind of change, with a limit for each kind.
2. **E47:** take the song before the fault as the comparison, and give the critic a register metric.
3. **E08:** log the start and the end of the write, and aim the kills between them.

## 6. Plan, fixed before any unit was counted

**Question.** For each recorded entry with a comparison or a check: in how many of the units it counts could the two sides differ, or
the check fail? A unit that could not is no evidence, whatever the p value.

**Data.** The runs of record named in `docs/lab/paper/experiments.md`, in the private run repository (read only), and the analysis code on `main`.

**Order.** The six entries that met their criterion and carry a reason first (E02, E04, E05, E06, E08, E47), then the others.

**A unit is fixed when one of these holds.** (a) Both arms got the same input. (b) Both arms are at the floor or the ceiling.
(c) The tool in the experiment cannot use what is tested. (d) The test data are made so that the pass is certain. (e) The unit repeats
another one because the program is deterministic, and it is counted as new.

**Two different things, kept apart.** "Fixed": the unit could not come out otherwise for any program. "Tied": it could, and did not. A tie
is a result; a fixed unit is not. Where only the data show ties and the code does not show why, the row says "tied, cause open".

**Controls.** E50 (3 of 83 codes) and E11 (no pool) must come out as limited. For each of the six, one concrete change of the recorded
data that makes it fail, tried on a copy of the rule.

**How known.** "Ran": counted by the script beside this page. "Read": from the code or the text. "Inferred": concluded from the two.
E43 and E63 are sealed and left out.

**What came of the controls.** Both came out as limited: E50 with 3 of 83, E11 with 0 of 48. Each of the six has a change that makes it fail.

## 7. What was not checked

- The edits were tried on scratch copies: each old text occurs once, the line counts are equal, and the table check finds no problem in the three files.
- No program was run. "Only a program fault could give a miss" (E04) and "the critic cannot see it" (E47) come from the code and agree with the records.
- E08: a kill before the earliest stored version may still have hit an unfinished write. The run has no record of it.
- E35: that its labels come from separate code is the file's own statement; the two were not compared.
- E03: the added drum track gave 6 different velocity curves in 7 songs, so it is not one measurement like swing (counted once by hand, not in the script).
- E01, E07, E09, E17, E29, E39 and the entries of section 2.3 were taken from the papers and the earlier pages, not counted again.
- The analysis code was read on `main`. For the six entries it differs from the code of the runs only in two comment lines per file (compared).
- `mgchart-manuscript.md` was not searched.

## Second reading by the research lead (2026-12-23, 06:56 EST)

Counted again from the recorded files with my own short script, or read in the code of the runs:

- **E04:** the second detector finds 96, 96, 94, 0, 96, 96 and 96 copies, 574 in all, and none of the inner-voice kind. Confirmed.
- **E08:** 595 kills. The way early and late kills are told apart is sound: the version found afterwards is looked up among those accepted before. The counts 203 and 163 are the helper's.
- **E10:** 72 of 72 song files are the same bytes with the guard on and off. Confirmed.
- **E47, corrected:** "cannot see" was too strong. The dissonance count leaves out two notes on the same pitch (`analysis.cpp` at 3190b5597e). An octave move that lands on another note's pitch can therefore change the value a little. The three sentences now say "hardly". Sections 1 and 2 above are to be read that way.
- That all 28 kinds of planted copy in E04 lie inside the finder's tolerances was not checked a second time.

All 20 pairs are applied. No registered outcome was changed.
