# What did each recorded experiment really compare?

Group R82, 2026-12-23. The plan was committed at 05:53 EST, before any unit was counted. Data: the runs of record in the private run
repository (read only). Script: `what_each_entry_compared.py`, beside this page. "Read", "ran" and "inferred" say how a statement is known.
No registered outcome was computed again. No paper was changed; the proposed edits are in section 5.

## 1. Answer in brief

- **No other entry hides refusals the way E51 did.** The script opened every recorded call of 34 entries, 100,084 calls (ran). Only E46 lost its own
  units to an error inside an exit-0 answer, and all three papers name that.
- **But seven entries compared less than planned, or on less, and no paper says fully what was missing:** E41, E50, E11, E49, E09, E36 and a small part of E48.
- **E41 is closest to E51.** A whole planned part, 24 songs with 3 seeds each, was not run. The run's own notes say so. No paper does.
- **E50 is the one where it matters most.** 31 of its 83 error codes rest on one item, where 25 were tried. Its p value is close to the line (0.0416).
- **E03 has an open promise.** Swing was measured on a test track added to each song. The deviation log (line 38) says the paper will state this. It does not.
- For six of the seven the missing units cannot change the registered outcome. For E50 this cannot be ruled out (section 4).

## 2. All entries

Made by the script (ran). "Planned" is the registered number of `experiments.md` section 5.2, or the number tried where the text gives only a rough one (E50).
"With a value" means that the unit could take part in the comparison. For E11 it means that more than one metric varied; for E17 that a cadence could be judged.
In entries that plant faults, a refusal is a value. E32 and E44 stopped in the analysis: E44's units exist, but it has no result.

| Entry | Planned | With a value | Missing | Reasons (count) | Also |
|---|---|---|---|---|---|
| E01 | 450 | 450 | 0.0% | - | - |
| E02 | 24 | 24 | 0.0% | - | 2 further strata not estimable (sources absent) |
| E03 | 120 | 118 | 1.7% | no change measured: swing main-11, swing main-12 (2) | measured on an added test track: swing 24 songs, velocity 7 songs |
| E04 | 672 | 670 | 0.3% | planting refused (ornament level 4) (2) | - |
| E05 | 900 | 900 | 0.0% | - | 33 refusals were internal errors, all of one class |
| E06 | 990 | 990 | 0.0% | - | - |
| E07 | 50 | 50 | 0.0% | - | recorded plans not estimable |
| E08 | 1,000 | 595 | 40.5% | the operation finished before the kill (405) | - |
| E09 | 480 | 400 | 16.7% | interval.gap_fill unknown, score from three metrics (80) | 4 of 24 briefs |
| E10 | 288 | 288 | 0.0% | - | - |
| E11 | 48 | 14 | 70.8% | all 32 candidates score the same (10); only one of the four metrics varies (24) | 8 pools lack interval.gap_fill; in 13 pools with one varying metric chebyshev did not pick its best value |
| E13 | 14 | 0 | 100.0% | recorded source not in the checkout (14) | whole entry |
| E14 | 21 | 0 | 100.0% | no_policy_parameter (21) | whole entry |
| E15 | 24 | 0 | 100.0% | result never written (archive too large) (24) | whole entry |
| E17 | 24 | 12 | 50.0% | no section end with a cadence that can be judged (counts as 0) (12) | - |
| E29 | 1,440 | 1,440 | 0.0% | - | 0 of 24 briefs differ between arms |
| E31 | 216 | 0 | 100.0% | no command measures album links (216) | whole entry; 216 cells made |
| E32 | 240 | 0 | 100.0% | analysis stopped (no result) (240) | whole entry |
| E34 | 240 | 240 | 0.0% | - | - |
| E35 | 97 | 96 | 1.0% | missing_in_app (1) | - |
| E36 | 200 | 131 | 34.5% | script not run for that role (69) | 3 of 20 roles have no tools; roles that only analyse get one script |
| E39 | 17 | 3 | 82.4% | not representable or no result (12); estimate is zero, no sign (2) | - |
| E41 | 898 | 825 | 8.1% | section_reorder, no case could be made (44); metric without a value on any case (29) | 4 such metrics; the planned part on 24 songs x 3 seeds was not run |
| E42 | 240 | 240 | 0.0% | - | - |
| E44 | 480 | 480 | 0.0% | - | no result; in 90 of 480 an engine refused and another one played |
| E46 | 420 | 350 | 16.7% | mgl.arr.too_many_tracks (70) | two censuses; all at 16 tracks |
| E47 | 288 | 283 | 1.7% | no_eligible_window (5) | main-13, main-14, main-15 |
| E48 | 600 | 600 | 0.0% | - | second part: 2 of 24 critic reports were cut off |
| E49 | 80,000 | 60,020 | 25.0% | wrong documents never made (17,890); right documents short (2,100) | valid 17900, invalid 2110, bytes 20000, uniform 20010 (970 invalid) |
| E50 | 2,075 | 1,308 | 37.0% | the song version did not raise the error code (767) | 34 codes hit; 31 of 83 codes rest on one item |
| E52 | 5,040 | 4,896 | 2.9% | tritone case not run (144) | no result (method refused) |
| E56 | 14 | 0 | 100.0% | recorded source not in the checkout (14) | whole entry |
| E57 | 14 | 0 | 100.0% | recorded source not in the checkout (14) | whole entry |
| E58 | 14 | 0 | 100.0% | recorded source not in the checkout (14) | whole entry |
| E59 | 240 | 240 | 0.0% | - | metrics left out of the composite: 4 on 24 items, 6 on 216 items |
| E60 | 120 | 120 | 0.0% | - | - |
| E64 | 2,976 | 2,845 | 4.4% | metric without a value on that song (131) | 1 of 124 metrics has no value on any song; 19 lack one on some song |
| E65 | 1,368 | 1,368 | 0.0% | - | in 1,268 cells the plan's own sections stayed (stated) |

E26 was never started, so there is nothing to count. E51 is done already (`unexplained-failures.md`). The two sealed entries were left out.

## 3. Refusals inside calls that ended with exit 0

The script reads every part of every answer and looks for an `error`, a word such as refused or skipped, or a check without a verdict (ran).

| Entry | What was found | Calls | Named in a paper? |
|---|---|---|---|
| E46 | every stage at 16 tracks failed (`mgl.arr.too_many_tracks`) | 2 of 3 | yes, all three |
| E47 | 5 planted pairs skipped; the guard arm does not apply to 96 pairs of two fault kinds | 24 of 25 | the 5: yes. The 96: no (a side result, not proposed) |
| E31 | some seam metrics not measured | 144 of 3,096 | entry has no result; its seam numbers are not used |
| E02 | one red-team swap does not apply to one song | 1 of 2,208 | no (one of 24, a side check) |
| E02, E10, E65 | the chord check of `adherence` gave no verdict: "no chord map" | all 623, 288 and 1,369 | E10: "five checks". E65: no, proposed. E02 does not use it |
| E15 | `theory` commands refused songs with overlapping notes | 33 of 3,121 | entry has no result |

The other entries have none. Calls with another exit than 0 are planted faults, kills or known refusals (E04 two, E31 and E32 a missing command or record).

**Controls (ran).** On E51 the script finds the 57 refused songs that are known. In a copy of E42 one good call was changed to a refusal while its exit stayed 0:
the script reported 0 such calls before and 1 after, with the right file name (`call-0101.json`).

## 4. Entries with more than 5% missing, or with missing units of one kind

### 4.1 Stated in the papers with the number

Line numbers are of `manuscript.md` at eda966f969 unless another file is named (read).

| Entry | Missing | The line |
|---|---|---|
| E03 | swing on 2 of 24 songs, both in 6/8 | 1141: "swing undefined on 2 (the two undefined songs count as 0)" and "all in the two songs in 6/8" |
| E04 | 2 of 672, one kind of planting | 1142: "with 2 refused plantings as misses 0.997" |
| E08 | 405 of 1,000 | 1145: "595 of the 1,000 histories had a process killed" |
| E17 | 12 of 24 songs | 1147: "In 12 of 24 songs no section end had a cadence that could be judged; these count as 0 in both arms" |
| E39 | 14 of 17 | 1094: "Only 5 of 17 contrasts reached this check, against 8 expected; only three have a label" |
| E46 | 35 stage timings in each of two censuses | 1342: "stages of the timing benchmark failed, all on projects with 16 melodic tracks"; the number is in `experiments.md` 5.3.1: "all 35 stage timings at 16 tracks failed" |
| E47 | 5 of 288, two fault kinds in 3 songs | 1152: "Five of the 288 planned pairs were skipped because the song had no place where that fault could be planted" |
| E52 | 144 of 5,040, one case | `experiments.md` 702: "The tritone case and the Albrecht-Shanahan arm were not run" (no number; the entry has no result) |
| E13, E56, E57, E58 | everything | 1337: "14 recorded source files are missing; whole entry" |
| E14, E15, E31, E32 | everything | 1330-1340, each with its reason |
| E35 | 1 of 97 tools | 1341: "For the other 96 of 97 tools" |

### 4.2 Not stated, or stated without the number

| Entry | What is missing (ran) | What the papers say now (read) | Can it change the stated outcome? |
|---|---|---|---|
| E41 | (a) the part on 24 songs x 3 seeds: 0 of 72 run. (b) 73 of 898 relations: all 44 on section order, and 29 of four metrics that never had a value | (a) nothing. (b) the 73, without the two causes | No. The outcome is "not met" because 8 relations failed. More units can add failures, not remove these. The share 0.990 could move |
| E50 | 767 of 2,075 items. 34 codes lost items; 31 of 83 rest on one. All 13 schema codes and all 8 harmony codes are among the 31 | 1,308 items; nothing on the 31 codes | **Cannot be ruled out.** Each code counts the same. All 31 codes show no difference on their one item. More items could move them, and p is 0.0416 |
| E11 | In 34 of 48 pools at most one of four metrics varied, so there was nothing to trade off. 8 pools lack one metric | that the pass value cannot differ by construction; that first picks differ in 24 pools | No: it has no criterion, and the pass value is fixed for each pool. But the 24 mean less: 13 of them are ties broken by name |
| E49 | 17,890 of 20,000 wrong texts were never made | 40,010 cases of 80,000, without the kind | No. It is "not met" because of 4 right texts. But "0 crashes" rests mostly on right texts and random bytes |
| E09 | in 4 of 24 briefs (80 of 480 songs) one of four metrics has no value | nothing | No. The share is 0.996 against a line of 0.5, and each of the four metrics alone gives at least 0.99 |
| E36 | 69 of at most 200 cases; 3 roles have no tools, 4 roles get one script | 131 cases (the "up to 200" only in `experiments.md` 550) | No. The missing cases have no tool that could be misused (inferred from the run's notes) |
| E48 | second part only: 2 of 24 critic reports stop at 64 findings | 377 of 709 called contradicted, no limit named | No. The outcome rests on the other 600 statements, which are complete |

Causes, as far as they are known:

- **E41 (read).** The run's `deviations.md` says: the command "takes no song and checks generated cases only". Every section-order case gave `section_reorder.needs_mgl_document`.
- **E50 (ran, code read).** The experiment pasted each error example into 24 songs. It kept a version only if the first error was the wanted one.
  Of the 767, 576 gave another error, 110 gave the wanted error later, and 81 gave none. So our way of making items failed, not the program.
- **E11 (ran, code read).** In 10 pools all 32 seeds give the same score. In 24 pools only `rhythm.accent_alignment` varies. There, `chebyshev` and `sweep` look at the worst
  metric, which is constant, so all candidates tie, and the lowest name wins. In 13 pools this was not the best candidate. MG-1230 on `main` now prefers the better one in such a tie (read, not run).
- **E09 and E11 (ran).** The same four songs lack `interval.gap_fill`: main-10, 11, 13 and 15.
- **E49 (read).** The tool fixes the mix of right and wrong texts. The run's notes say so. 60,020 cases ran. The papers' 40,010 are two arms only (20,010 from the grammar and 20,000 random
  bytes). The four rejected sentences are all in the third arm (`uniform`, 20,010), so they are not among the 40,010. The papers read as if they were.

**E03, not a missing unit but the wrong name for one (read and ran).** Swing was measured on an added track `E03_SWING` in all 24 songs, and velocity on an added drum track in 7 songs.
Deviation log, line 38: "The paper reports swing and those drum-velocity results as engine-parameter adherence on a probe track, not as the songs' own tracks." No paper does.

**E64 (ran), below the limit.** 131 of 2,976 pairs of metric and song have no value (4.4%). One metric, `tension.curve_correlation`, has none on any song, so the control could not test it.
**E59 (ran), stated in part.** The composite leaves out 4 metrics for the songs and 6 for the trivial patterns. The papers say that items can be scored on different weights, and give a later result on common metrics.

## 5. Proposed edits

Each old text occurs once in its file. No edit adds or removes a line. All were applied to scratch copies: the line counts stayed the same, and the table check found 0 problems.
Files are in `docs/lab/paper/`. The order is by importance.

**1. E41, `manuscript.md`**

```text
OLD: 1,000 generated cases per relation for the metrics, in 3/4 and 4/4 only
NEW: The planned part on 24 songs x 3 seeds was not run, because the command takes no song. The 73 are all 44 relations on section order (no generated case could be reordered) and 29 relations of four metrics that never had a value. 1,000 generated cases per relation for the metrics, in 3/4 and 4/4 only
```

**2. E41, `manuscript.md`**

```text
OLD: and E48's stored-critique part was not run (item 42).
NEW: and E48's stored-critique part was not run (item 42). E41's part on the 24 songs was not run either.
```

**3. E41, `technical-report.md`**

```text
OLD: 8 violated; 73 unchecked |
NEW: 8 violated; 73 unchecked (all 44 on section order, 29 of four metrics without a value); the planned part on 24 songs x 3 seeds was not run |
```

**4. E41, `experiments.md`**

```text
OLD: 113 respelling cells compare a song with itself (2026-12-23).
NEW: 113 respelling cells compare a song with itself (2026-12-23). The registered part on 24 songs x 3 seeds was not run: the command takes no song (2026-12-23).
```

**5. E50, `manuscript.md`**

```text
OLD: 83 error codes (1,308 items per arm);
NEW: 83 error codes (1,308 items per arm, of 2,075 tried at 25 per code; the other 767 gave another error first, or none, once the example stood in a song, so 31 of the 83 codes rest on one item);
```

**6. E50, `technical-report.md`**

```text
OLD: 83 codes (10 unreachable), 1,308 items per arm |
NEW: 83 codes (10 unreachable), 1,308 items per arm of 2,075 tried; 31 codes rest on one item |
```

**7. E50, `experiments.md`**

```text
OLD: - E50 uses a mechanical repairer; the result is a mechanism result, never a model result.
NEW: - E50 uses a mechanical repairer; the result is a mechanism result, never a model result. 31 of its 83 codes rest on one item (2026-12-23).
```

**8. E11, `manuscript.md`**

```text
OLD: so the rankers cannot differ by construction; this is not agreement between them |
NEW: so the rankers cannot differ by construction; this is not agreement between them. Only 14 of the 48 pools had more than one metric that varied: in 10 all 32 candidates scored the same, and in 24 one of the four metrics varied. 13 of the 24 different first picks come from these 24 pools, where two rankers broke a tie by name and missed the best candidate |
```

**9. E11, `technical-report.md`**

```text
OLD: first picks differ in 24 |
NEW: first picks differ in 24, 13 of them through ties broken by name; more than one metric varied in only 14 pools |
```

**10. E49, `manuscript.md`**

```text
OLD: 40,010 cases counted, against 80,000 registered over four arms;
NEW: 40,010 cases counted, against 80,000 registered over four arms; of the 20,000 wrong texts planned the tool made 2,110, because it fixes its own mix, so wrong texts were tested much less than planned; the third arm (20,010 texts) ran but is not in the 40,010, and the four rejected sentences come from it;
```

**11. E49, `technical-report.md`**

```text
OLD: 40,010 cases of 80,000 |
NEW: 40,010 cases of 80,000; 2,110 wrong texts of 20,000 planned; the 4 rejected sentences come from a third arm of 20,010, not counted here |
```

**12. E09, `manuscript.md`**

```text
OLD: and in 5 of the 24 briefs it does not change the composite;
NEW: and in 5 of the 24 briefs it does not change the composite; in 4 briefs one of the four metrics has no value, so the composite is the mean of three;
```

**13. E09, `technical-report.md`**

```text
OLD: fixed plans, only the generated parts vary |
NEW: fixed plans, only the generated parts vary; in 4 of 24 briefs the score rests on three metrics, not four |
```

**14. E36, `manuscript.md`**

```text
OLD: Nine scripts repeated over the roles;
NEW: 131 of at most 200 planned cases: 13 roles got nine scripts, 4 roles that only analyse got one, 3 roles have no tools, and ten further cases do not depend on a role;
```

**15. E36, `technical-report.md`**

```text
OLD: | 131 distinct cases |
NEW: | 131 distinct cases of at most 200 planned; 3 of 20 roles have no tools |
```

**16. E03, `manuscript.md`**

```text
OLD: The product measures itself | smallest median
NEW: The product measures itself. Swing was measured on a test track added to each song, and velocity on an added drum track in the 7 songs without drums, not on the songs' own tracks | smallest median
```

**17. E03, `technical-report.md`**

```text
OLD: the two songs with undefined swing count as 0 |
NEW: the two songs with undefined swing count as 0; swing was measured on an added test track in all songs, velocity on an added drum track in 7 |
```

**18. E03, `experiments.md`**

```text
OLD: Dead zones are counted and reported beside each rho.
NEW: Dead zones are counted and reported beside each rho. Swing, and velocity in 7 songs, describe an added test track, not the songs' own tracks (2026-12-23).
```

**19. E48, `manuscript.md`**

```text
OLD: called 377 of 709 contradicted, all wrongly:
NEW: called 377 of 709 contradicted (two of the 24 critic reports stop at the limit of 64 findings), all wrongly:
```

**20. E65, `manuscript.md`**

```text
OLD: tempo was never wrong.
NEW: tempo was never wrong, and the chord check gave no verdict in any cell.
```

## 6. For engineering

One gap: on `main` the command `validity metamorphic` still takes no song (its help row says "no song needed", `src/cli/studio/studio_validity.cpp` line 606, read).
So the missing part of E41 cannot be run on the current program either. It needs a song input. Nothing else has to be built for these findings.

## 7. What was not checked

- E26 has no run. The sealed entries were not opened.
- The numbers inside a unit were not computed again. A unit counts as "with a value" when the run's own files list one.
- The script knows a list of words for "no value" (in `BAD_WORDS`) and the field `error`. A refusal in other words would be missed. All status words of every command were looked at once by hand.
- E39 keeps no recorded calls in its run of record. Its units come from its result file.
- For E48 it was not checked how many findings the two cut reports would have had.
- `mgchart-manuscript.md` was not searched, because it reports other studies.

## Second reading by the research lead (2026-12-23, 06:15 EST)

- Counted again with my own lines: E50 has 1,308 items in 83 codes, 31 codes with one item, 2,075 tried at 25 per code. E41's own notes say that the part on 24 songs was not run. The promise on E03 stands in the deviation log (line 38). The other four entries rest on the first reading.
- All 20 edits of section 5 are applied. Table, number and key checks pass. No registered outcome was changed.
- For E50 the papers now show how thin the base is. Whether its result would hold with 25 items for every code is open; that would be a new, exploratory entry.
