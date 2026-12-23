# Do the papers say what the runs say about themselves?

Group R86, 2026-12-23. The plan (section 8) was committed at 06:43 EST, before any result was written here (3285962e94).
"Ran", "read" and "inferred" say how a statement is known. No paper was edited. Section 6 holds 39 old/new pairs. No outcome of record changes.

## 1. Answer in brief

- **Often, but not always.** The 24 run folders with notes hold 83 of them. Most are stated or do not matter. For 12 topics a reader would take a result differently, and no paper says it.
- **E47 also fits a condition that its registration calls contrary.** The critic still names the place in 161 of 213 pairs after the fault is gone. The registration says that a critic which
  "keeps flagging fixed ones" narrows C04-R3. The result file says so itself. C04-R3 is one of the six reasons in the count that meets its threshold exactly. **This needs a ruling.**
- **E06's clash check never ran.** It was registered as on, and the result file says "0 semantic flags". But the field is missing in all 960 recorded replies, and the code computes it only for a merge, not for the direct edits (command line) and promotions (MCP) that the run used. `origin/main` still has the same condition (read).
- **Two objections that were built into the runs as tests came out as the critics expected, and no paper says so.** E06: 30 of 30 notes written for an old chord were accepted. E02: the program's section check passed 23 of 23
  songs whose sections had exchanged their notes.
- **Six of E41's eight violations come from a relation that the entry does not list** (velocity scaling). Without it two remain, so the criterion is still missed.
- **The automatic deviation report says "none" for almost every entry, but it did not check eleven groups of facts.**

## 2. What is missing: could change how a reader takes the result

| Entry | What the run says | How checked | In a paper? | Pairs |
|---|---|---|---|---|
| E47 (met) | `persistence_note`: the contrary consequence "also names a critic that keeps flagging fixed faults"; 161 of 213 (0.756) | read; registration text read | Only the 163 of 283 before the fault; not the tie to the contrary condition | 1-4 |
| E06 (met) | "the semantic merge check is the promote report's `semantic` list"; RT-C07-2 30 of 30 | ran: field in 0 of 960 replies; read: `src/workspace/merge_action.cpp:44` at 3190b5597 (`if (!promote)`) | No | 5-7 |
| E41 (not met) | "also checks velocity scaling, which the entry does not list" | ran: 114 of 898 relations, 6 of 8 violations; the rest 713 held, 2 violated, 69 unchecked | No. The papers name the six metrics, but not that the relation was added | 8-11 |
| E08 (met) | `not_scripted`: autosave, promote | read: `stops_by_op` has 564 commits, 322 commits on a branch and 114 merges, 1,000 in all | No | 12-14 |
| E02 (met) | RT-C17-1 upheld, 23 of 23; twelve side effects named | read | No. The registration asks for the side effects to be named | 15-16 |
| E48 (met) | 512 flips in 33,951 comparisons, "not a defect" | read; 11 of 24 songs counted (ran) | No. The registration lists flips under its contrary result | 17-18 |
| E10 (not met) | guard flags are reported per arm | ran: the arms with and without guards agree in 72 of 72 cases in every field | No. The registered consequence was "Guards show no difference: reported" | 19-21 |
| E29 (no result) | "deviation": the 48 failed cases come from the run, not from the registered set | ran: all 48 fail `brief.key`, 5 briefs, none repaired | No, also not in `deviations.md` | 22-23 |
| all with 24 songs | two pairs of songs are related by construction (E04, E09, E17) | read: result files and `v2/deviation-log.md`, line 28 | No, although `v2/deviation-log.md` has it | 24 |
| E07 (met) | the decompile path is not estimable | read | No | 25-26 |
| E42 (met) | three kinds of paraphrase stand for six | read: result file and README of the set | No | 27-28 |
| E35 (no result) | the oracle is C++ inside the program, not the registered Python | read | No | 29-30 |

## 3. Details for the technical level only

| Entry | Note | Pair |
|---|---|---|
| E49 | four side results not measured; the runner marks the rule of three as an undeclared method, "major". The registration itself uses that rule in its text, so this is a gap in the registration, not in the analysis (inferred) | 31 |
| E59 | permutation test not computed; list of metrics fixed by a ruling before the run | 32 |
| E64 | the rule that separates format loss from a violation searches for words in metric descriptions | 33 |
| E17 | section ends scored in memory; two songs' files differ by 68 shortened notes | 34 |
| E46, E15, E58 | parts that this build could not have measured in any case. They matter for a rerun | 35, 36, 37 |
| E60 | one command only | 38 |
| E10, E47 | genre mapping; exact expectation instead of shuffles | in their pairs for `experiments.md` |
| all | the automatic deviation report | 39 |

## 4. Every entry: stated, missing or not needed

| Entry | Stated in a paper (line of `manuscript.md` at d21bd28215 unless named) | Not needed, and why |
|---|---|---|
| E01, E03, E05, E09, E11, E34, E65 | no run notes; texts in the result files stand in the table rows (1086-1101, 1141-1143): dead zones, seed-insensitive briefs, one pass value per pool, 23 presets against 56 | - |
| E02 | recorded strata missing (1140) | script folder renamed; `snapshot` and `metrics` used instead of `reproduce` and `analyze` (same values) |
| E04 | limit p with 24 equal means; missing negative source (1142, 1346) | - |
| E06 | - | setup command; the halves of the 300 |
| E07 | MusicXML; recorded part (1089, 1346) | licence labels: the build has none to lose |
| E10 | composite is no quality judgement (6.1, 1186) | the legacy command is the only one with the guard switch |
| E13, E56, E57, E58 | lost files (1337, 1213) | tool choices for parts that never ran |
| E14 | no such setting (1338) | two policy columns equal by design: no cell was observed |
| E15 | 100 ms sampling (`experiments.md` 682) | slower second sweep |
| E17 | transition engine inactive; guard not computed (1147, 1160) | which feature the entry is cited for |
| E29 | no brief differs (1148) | how best-of-12 was built; export for listening |
| E31 | link detector missing, B equals C, briefs share songs (1149, 1347, 1908) | detector shares a library with the loop: the primary was never computed |
| E32, E44, E52 | the errors and the guard (1332-1335) | settings of analyses that gave no result |
| E36 | cases per role (1093) | - |
| E39 | 5 of 17 reached, labels (1094) | rules for zeros and seeds: the label uses the sign only |
| E41 | songs not run; stored tables (1095, since today) | - |
| E42 | agreement only; defaults (1096) | which command gave the fields |
| E46 | failed stages (1342) | one process per census; no threshold in the analysis |
| E48 | missing module (1097) | - |
| E49 | mix of cases; 10 s limit (1098, since today) | successive seeds |
| E50 | item counts, message text, narrower measure (1153, 1176) | raw p only |
| E51 | control inside the passing range; refused songs (1343) | - |
| E59 | metrics unknown after import; guard (1155) | file moves; prompt counts of a part that never ran |
| E60 | designed refusal (1099) | setup command |
| E64 | - | - |

## 5. Check of the method, and what goes to the lead

- **Control.** E41 (stored tables) and E49 (10-second limit) come out as "stated since today", as expected. The same reading of E41 found one more note that nobody had taken over.
- **Attack on three notes called "stated".**
  - E36, "ten further cases do not depend on a role": held. 13 roles x 9 + 4 x 1 = 121, plus 8 limit and 2 grant cases = 131 (ran).
  - E51, 57 of 72 versions refused: held (57 `voice_refused`, ran).
  - E47, "163 before the fault": **did not hold.** It had looked like the same fact as the persistence note. The number is close, but the tie to the registered contrary condition was missing.
- **For a ruling:** (a) does E47's persistence narrow C04-R3, and does C04-R3 stay in the count of six (`manuscript.md` 1191-1199)? The registration gives no number, and its falsifier is not met. Pairs 1-4 state the fact only.
  (b) The same question for E48's flips, with 1.5% a much weaker case.
- **`deviations.md` is append-only and was not touched.** The run notes of E29 (cases) and E31 (album briefs) call themselves "deviation", but neither has an item there.
- **Listed only** ("Consequences fixed before the runs", `manuscript.md` 1103-1110): "six metrics under velocity scaling" would need the words "a relation that the entry does not list".
- **For engineering, a proposal:** a reader of a result file cannot tell "0 clash warnings" from "not checked". The field should be empty when the check did not run. Whether a promotion should run the check is a product question.
  `src/workspace/merge_action.cpp` on `origin/main` skips it for a promotion too (read, line 56).

## 6. Proposed pairs

Each old text occurs once in its file, and no pair adds or removes a line. Files are in `docs/lab/paper/`.

**1. E47, `manuscript.md`**

```text
OLD: register collisions gained none. Five of the
NEW: register collisions gained none. With the fault removed, it still named the place in 161 of the 213 pairs where it had found the fault; the registration lists a critic that "keeps flagging fixed ones" as a contrary result, but sets no number and does not make it part of the pass rule. Five of the
```

**2. E47, `manuscript.md`**

```text
OLD: (k) E50 meets its criterion and its falsifier at once, because
NEW: (k) E47 meets its criterion, but it also fits a condition that its registration lists under "contrary" (it keeps naming places after the fault is gone, 161 of 213), for which no number was set. E50 meets its criterion and its falsifier at once, because
```

**3. E47, `technical-report.md`**

```text
OLD: and in 163 before the fault. Five of the
NEW: and in 163 before the fault; of the 213, 161 were still named with the fault removed, which the registration lists as a contrary result without a number. Five of the
```

**4. E47, `experiments.md`**

```text
OLD: - E47's critic is deterministic, and
NEW: - E47's critic still named 161 of the 213 found places after the fault was removed; the registration lists that as a contrary result without a number (2026-12-23). The random baseline is the exact expected value of each pair, not the registered 1,000 shuffles, which would only estimate it. The critic is deterministic, and
```

**5. E06, `manuscript.md`**

```text
OLD: One-note edits beside a region lock only. Scores the decision, not the notes |
NEW: One-note edits beside a region lock only. Scores the decision, not the notes. The check for musical clashes, registered as on, never ran: this build runs it when two branches are merged, not on a direct edit or a promotion, the two ways used here. In a registered side test without locks, 30 of 30 melody notes written for a chord that had since been changed were accepted without a warning, as the registration expected |
```

**6. E06, `technical-report.md`**

```text
OLD: one-note edits beside a region lock only |
NEW: one-note edits beside a region lock only; the registered check for musical clashes never ran on the two ways used; without locks, 30 of 30 notes written for a chord that had since been changed were accepted, as expected |
```

**7. E06, `experiments.md`**

```text
OLD: - E06 scores the lock and scope decision, not the notes that result;
NEW: - E06 scores the lock and scope decision, not the notes that result; the 0 clash warnings in its result file mean "not checked", because this build has no clash check on a direct edit or a promotion (2026-12-23);
```

**8. E41, `manuscript.md`**

```text
OLD: 8 of 898 declared metric relations were violated and
NEW: 8 of 898 declared metric relations were violated (6 of the 8 under velocity scaling, which the program adds to the registered list) and
```

**9. E41, `manuscript.md`**

```text
OLD: because the command takes no song. The 73 are
NEW: because the command takes no song. Velocity scaling is not in the registered list of relations; 114 of the 898 relations and 6 of the 8 violations come from it. Without it 713 of 715 checked relations held and 2 were violated, so the criterion is still not met. The 73 are
```

**10. E41, `technical-report.md`**

```text
OLD: without them 704 of 712); 8 violated; 73 unchecked
NEW: without them 704 of 712); 8 violated, 6 of them under velocity scaling, which is not in the registered list (without it 713 of 715 checked held); 73 unchecked
```

**11. E41, `experiments.md`**

```text
OLD: - E41 checks metrics against relations declared in advance.
NEW: - E41 checks metrics against relations declared in advance. One of them, velocity scaling, is not in the registered list; 114 of the 898 relations and 6 of the 8 violations come from it. The control that must fail is one built into the program, not the registered random change of pitches (2026-12-23).
```

**12. E08, `manuscript.md`**

```text
OLD: in 405 the operation finished first. No power-cut arm |
NEW: in 405 the operation finished first. The stops were planned only in commits and merges; autosave and promotion, also registered, were not tested. No power-cut arm |
```

**13. E08, `technical-report.md`**

```text
OLD: 0 of 595 lost [0, 0.0064], p 0.0025 on those (not registered) |
NEW: 0 of 595 lost [0, 0.0064], p 0.0025 on those (not registered); commits and merges only, autosave and promotion not tested |
```

**14. E08, `experiments.md`**

```text
OLD: - E08 kills processes; it has no power-cut arm.
NEW: - E08 kills processes; it has no power-cut arm. It interrupts commits and merges; autosave and promotion, also registered, were not tested (2026-12-23).
```

**15. E02, `manuscript.md`**

```text
OLD: Plans written in an agent session as fixtures, not by the recorded Claude version;
NEW: The program's own section check is no substitute for the measure used here: it still passed in 23 of 23 songs after the notes of two sections had been exchanged. Plans written in an agent session as fixtures, not by the recorded Claude version;
```

**16. E02, `technical-report.md`**

```text
OLD: so nothing is shown about it; fixture plans; strata
NEW: so nothing is shown about it; the program's own section check, tried beside it, passed in 23 of 23 songs whose sections had exchanged their notes; against the margin of 0.05, a flat plan changed 4 of 26 other measures and a plan without themes 8 of 25 (named in `secondary.offtarget_effects`); fixture plans; strata
```

**17. E48, `manuscript.md`**

```text
OLD: The stored-critique part was not run (missing module) |
NEW: Between seeds, the critic began or stopped naming a place in 512 of 33,951 comparisons although the value at that place had not changed (11 of 24 songs); the registration lists such changes as a contrary result without a number. The stored-critique part was not run (missing module) |
```

**18. E48, `technical-report.md`**

```text
OLD: the checker drops a finding's bars); stored part not run |
NEW: the checker drops a finding's bars); in 512 of 33,951 comparisons between seeds a place was named or dropped although its value had not changed (11 of 24 songs); stored part not run |
```

**19. E10, `manuscript.md`**

```text
OLD: and 65 of 72 cases met all of them before the search |
NEW: and 65 of 72 cases met all of them before the search. The registered guards made no difference: with and without them all 72 cases ended with the same scores, and none was flagged |
```

**20. E10, `technical-report.md`**

```text
OLD: the smallest possible with 3 differing songs; guard not computed |
NEW: the smallest possible with 3 differing songs; the arms with and without guards gave the same scores in 72 of 72 cases; interpretation guard not computed |
```

**21. E10, `experiments.md`**

```text
OLD: - E10's composite is the weight-profile composite C_W under each song's preset profile, not E09's fitness composite;
NEW: - E10's composite is the weight-profile composite C_W under each song's preset profile, not E09's fitness composite; three of the eight genres were given a preset of another name (folk: singer_songwriter, hip-hop: boom_bap, chamber: classical);
```

**22. E29, `manuscript.md`**

```text
OLD: and 6 failed only the key check, which lies in the plan |
NEW: and 6 failed only the key check, which lies in the plan. The side test of repair on 48 failed cases took its cases from these runs instead of the registered set; all 48 failed that key check (5 briefs), both arms did the same in each, and none was repaired |
```

**23. E29, `technical-report.md`**

```text
OLD: 6 failed only the key of the plan); enters Holm
NEW: 6 failed only the key of the plan); the side test took 48 failed cases from these runs, not the registered set: all failed the key, none was repaired in either arm; enters Holm
```

**24. the 24 songs, `manuscript.md`**

```text
OLD:    album briefs are built from 24 songs, and neighbouring briefs share 5 of 6 songs.
NEW:    album briefs are built from 24 songs, and neighbouring briefs share 5 of 6 songs. Two pairs of the 24 songs are related too: main-02 and main-03 share the intervals and rhythm of one theme, main-13 and main-15 the intervals of another. E04 does not count these pairs as unrelated songs; the tests over 24 songs count all 24 (E09 and E17 gave the same result without the related songs).
```

**25. E07, `manuscript.md`**

```text
OLD: MusicXML was not measured; the recorded-plan part was not estimable (item 42) |
NEW: MusicXML was not measured; the registered way through plan text (compile, decompile, compile) was not run, because the `studio` program of this build cannot decompile; the recorded-plan part was not estimable (item 42) |
```

**26. E07, `technical-report.md`**

```text
OLD: first export not compared with the composition; recorded-plan part not estimable |
NEW: first export not compared with the composition; the registered way through decompiled plan text not run; recorded-plan part not estimable |
```

**27. E42, `manuscript.md`**

```text
OLD: Project-written paraphrases only |
NEW: Project-written paraphrases only, with three kinds of change: other words for the same thing (224 of the 240), an added opening sentence (87) and the passive voice (19, from 6 briefs). Three other registered kinds (function words, word order, verb to noun) were not used |
```

**28. E42, `technical-report.md`**

```text
OLD: agreement, not correct reading: 67 of 240 pairs match all stated targets |
NEW: agreement, not correct reading: 67 of 240 pairs match all stated targets; three of the six registered kinds of paraphrase have no pairs of their own |
```

**29. E35, `manuscript.md`**

```text
OLD: no invalid input was accepted (described only) |
NEW: no invalid input was accepted (described only; what counts as invalid was decided by a second checker built into the same program, not by the separate Python one that was registered) |
```

**30. E35, `experiments.md`**

```text
OLD: - E35's rate covers fuzzed cells only;
NEW: - E35's label "invalid" comes from a C++ checker inside the program, written from the schema rules alone, not from the registered separate Python one; error codes per refusal and the older baseline (MG-199) could not be measured (2026-12-23). Its rate covers fuzzed cells only;
```

**31. E49, `experiments.md`**

```text
OLD: - E49 bounds each analysis call at 3600 s;
NEW: - E49 did not measure four registered side results: the expected error per class, the stability of messages, time against input size, and shortened failing inputs. Its upper bound uses the rule of three, which the registration uses in its text but does not list as a method; the runner marks this as a major deviation (2026-12-23). It bounds each analysis call at 3600 s;
```

**32. E59, `experiments.md`**

```text
OLD: - E59 scores songs and controls after one SMF import.
NEW: - E59 scores songs and controls after one SMF import. The registered permutation test was not computed, because no validated method was available; the list of ten further metrics was fixed by a ruling of 2026-12-06, before the run.
```

**33. E64, `experiments.md`**

```text
OLD: - E64 sets the first plan-to-SMF crossing apart as format loss.
NEW: - E64 sets the first plan-to-SMF crossing apart as format loss. A move counts as such when the value becomes unknown, or when a search for set words in the metric's description finds the chord map or the section plan as an input (rule of 2026-12-06, before the run).
```

**34. E17, `experiments.md`**

```text
OLD: - E17 classifies cadences against one notes-only key per song,
NEW: - E17 scores the section ends on the notes in memory; in main-13 and main-15 the kept MIDI files shorten 68 overlapping notes, so they differ slightly from what was scored (2026-12-23). It classifies cadences against one notes-only key per song,
```

**35. E46, `experiments.md`**

```text
OLD: - E46 timed one host with no load control,
NEW: - E46 could not have measured four registered parts on this build even without the void: memory per cell, the point at 160 bars and 8 tracks, default against all metrics, and the 24 songs (2026-12-23). It timed one host with no load control,
```

**36. E15, `experiments.md`**

```text
OLD: - E15 polls endpoints every 100 ms,
NEW: - E15 would not count name lookups (DNS), because a system service makes them, not the program. It polls endpoints every 100 ms,
```

**37. E58, `experiments.md`**

```text
OLD: - E58 recompiles the accepted plans of the regenerated corpus, not X8's 183.
NEW: - E58 recompiles the accepted plans of the regenerated corpus, not X8's 183. Two of its four registered causes (export format version, engine version) cannot be tested on this build, with or without the lost files.
```

**38. E60, `experiments.md`**

```text
OLD: - E60's refusal rate of 1.0 is a design property, not a measured rate.
NEW: - E60's refusal rate of 1.0 is a design property, not a measured rate. All its edits use one command, `studio edit apply`.
```

**39. all entries, `technical-report.md`**

```text
OLD: an interval on plain counts; research ruled that their results stand (rulings §173).
NEW: an interval on plain counts; research ruled that their results stand (rulings §173). The deviation report that the runner adds to an entry says "none" in every case but E49, but it also says that eleven groups of facts, among them arms, unit, primary metric, exclusions and seeds, were not checked. So "none" does not show that nothing deviated.
```

## 7. Checks, and what was not read or run

- **Ran.** All pairs on scratch copies of the three files: every old text found once, line counts equal (2,480, 3,150 and 1,481), `check_tables.py` 0 problems.
- **Ran.** Counts from the run folders of record: E06's 960 replies, E41's relations, E10's cells, E29's 48 cases, E36's and E51's case numbers.
- **Read.** All notes in the run folders of record, also E15-r4, E39-r3 and E44-r2; every text of a reason, note or limit in the result files; the registrations of 21 entries for their contrary conditions.
- **Search.** "No paper says it" rests on word searches in the four files and reading these parts: `manuscript.md` 1010-1414 and 1820-2064, `technical-report.md` 1483-1600, `experiments.md` 452-985. The rest was only searched.
- Not run: any entry, build, test or provider. Not opened: request logs, prompts, reply texts, E43, E63. E39-r2's sub-runs are no runs of record and were left out.
- Not checked: whether later builds behave like the frozen one in E35 and E07.

## 8. The plan

1. For each entry, take the run of record named in `docs/lab/paper/experiments.md` (section 5.3). List every note of its `deviations.md`, and every reason, note or limitation text in its `result.json`.
2. Search `manuscript.md`, `technical-report.md`, `experiments.md` and `docs/lab/paper/deviations.md` for the same content, not only for the entry name. Quote the line.
3. A note is "stated" only when a paper says the same thing about the same entry. A paper that names the subject but not the limit is "missing".
4. Sort the missing notes: S (could change how a reader takes the result, needs a sentence), D (detail for the technical report), N (not needed). Give a reason for each.
5. Order: entries that met or missed a criterion first, descriptive entries after.
6. Control: E41 and E49 must come out as "stated since today". Three notes called "stated" are then attacked.
7. A run's note is itself a claim. Where the recorded data can check it cheaply, check it before it goes into a pair.

Not opened: request logs, prompts, reply texts, anything with "holdout" or "steer" in its name, E43 and E63.

## Second reading by the research lead (2026-12-23, 07:00 EST)

- **E47:** 213, 161, and for the guard-fact arm 97 and 34, counted again from the recorded replies. Ruling §258 in `rulings-2026-12-10.md`: outcome and count stay, C04-R3 is narrowed.
- **E41:** `velocity_scale` holds 104, 4 unchecked, 6 violated in the result file. The run's own note says that the entry does not list it.
- **E06, E29, E48:** the values stand in the result files as given.
- **For engineering, already done in part:** main's answer to an accepted proposal says "skipped" when the check for clashes did not run (MG-4156). So no new request.
- Nine pairs were rewritten before they were applied: 1 to 4 for the ruling, 12, 13, 14, 19 and 20 because group R87 had changed the same places. The other 30 are applied as they stand.
- Not checked a second time: the notes of E15, E17, E35, E42, E46, E49, E58, E59, E60 and E64.
