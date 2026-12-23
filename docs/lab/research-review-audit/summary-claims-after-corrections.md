# Do the summary claims still fit the corrected evidence?

Group R85, 2026-12-23. The plan was committed at 06:19 EST, before any sentence was judged (commit 0c3dde006f). "Ran", "read" and "inferred" say how a statement is known.
No paper was edited. Section 6 holds 30 old/new pairs.

## 1. Answer in brief

- **E50 says more than it can.** In its main comparison only 3 of the 83 error codes were able to change. The scripted repairer uses a hint only when it reads "did you mean X?". The recorded calls
  hold such a hint for exactly the three codes that changed (61 of 61 items repaired), and for none of the other 80 (ran). The papers say that 3 of 83 codes changed; none says that the other 80 could not.
- **This also answers a question left open today.** More items for the 31 thin codes would very likely not move the result: the same error example gives the same hint (inferred).
- **E41's seven failing engine parts were not measured in the run.** They were read from stored tables of the program's own tests. The run's notes say so; no paper does.
- **E49's "0 timeouts" counts only cases over 10 seconds.** The registered limit was 2 seconds. The run's notes say so; no paper does.
- **The abstract and introduction** need three limits (E50, E41, E59). The contributions need none. The first-revision conclusion (technical report 9.5) uses none of the nine entries.
- **The chart paper names none of the nine entries.** But its abstract, introduction and contributions say less clearly than its own later sections that some lines still vanish without a message,
  that the legacy loss is simulated, and that no crossing counts in the official reading.

## 2. E50: how the three codes were found

- **The rule (read).** `src/mgl/repair_turn.cpp` at 3190b5597: at the level "hint" the repairer takes the word in quotes from the message and replaces it by X, if the hint is exactly "did you mean X?".
  For any other hint it does what it does with the location alone.
- **The count (ran).** `summary-claims-after-corrections-e50.py`, beside this page, reads every recorded repair call. All 83 codes have calls at that level.

| Code | Items | Items with a usable hint | Repaired with the location | Repaired with the hint |
|---|---|---|---|---|
| `mgl.arr.unknown_instrument` | 25 | 25 | 0 | 25 |
| `mgl.sem.unknown_engine` | 25 | 25 | 0 | 25 |
| `mgl.sem.unknown_reference` | 11 | 11 | 0 | 11 |
| the other 80 | 1,247 | 0 | no difference | no difference |

- **What follows.** The p value of 0.0416 reflects how many of the listed codes have such a hint. It does not measure how well hints work. The papers' narrow sentence stays right: such a hint repaired three
  kinds of unknown names. `support-validity-review.md` (E50) already said that the three are the codes with a replacement. It did not say that the others were fixed at zero, and the papers did not take it over.
- The hint level also adds the message text (run notes, read). The repair needs it, because the wrong word stands only there.

## 3. Every sentence on the nine entries

Lines are those of 8806ea8764. "Pair" names the number in section 6. The rows of the result tables that were corrected today are left out unless something new was found.

### 3.1 `manuscript.md`

| Line | What it says | Verdict | Pair |
|---|---|---|---|
| 59 | E11 is one of three "support" entries without a criterion | holds | - |
| 60 | E03 missed because of dead zones in swing | holds; that swing was measured on an added track stands in the table | - |
| 60 | E41 and E49 went against their criterion | holds | - |
| 61 | E50 also meets the rule against it | needs a limit | 1 |
| 160-161 | 8 of 898 relations violated, 73 not checked (E41) | needs a limit | 9 |
| 161 | the parser rejected 4 sentences (E49) | holds | - |
| 939-941 | E03, E41 and E11 are related to X3, X6 and X7, and cover only part of the reruns | holds | - |
| 1082-1084 | counts of the 22 checks; E51 not estimable | holds | - |
| 1095 | 7 engine components failed (E41) | needs a limit | 10 |
| 1098 | 0 timeouts (E49) | needs a limit | 13 |
| 1103-1110 | consequences for E41 and E49 | **listed only**, section 4 | - |
| 1117-1119 | eleven entries failed the runner's self-check | holds | - |
| 1123 | E03 missed its dead-zone part | holds | - |
| 1124 | E50 met its criterion | holds with the next line | - |
| 1127 | E50 is narrow | needs a limit | 3 |
| 1153 | 3 of 83 codes changed (E50, table) | needs a limit | 4 |
| 1175 | the other 80 did not change (E50) | needs a limit | 2 |
| 1176-1178 | the narrow sentence on E50 | holds | - |
| 1189-1190 | C13-R1 is limited to the metrics whose relations hold (E41) | holds; the paragraph applies a rule fixed before the runs | - |
| 1197-1199 | E50 and E03 are not counted as newly backed | holds | - |
| 1346 | parts not run (E48, E41) | holds | - |
| 1362-1380 | deviation table | holds | - |
| 1631 | metrics named by E41 and E64 are marked as failing | holds | - |
| 1770 | how much the plan determines was not measured on the RC1 build | says less than E09 found, not more; no pair | - |
| 1835 | E48's checker rejected about half of the critic's sentences | holds | - |
| 1836 | the pass values of E11 cannot differ | needs a limit | 16 |
| 1841 | entries that reached less than planned (names only E49 and E39 of these) | needs a limit: E41, E51, E50 and E36 are missing | 15 |
| 1844-1847 | the cause in E51 | holds; its 5 of 24 songs come in with pair 15 | - |
| 1866 | E50 meets both rules | holds | - |
| 1908 | E11's pools come from one plan each | holds | - |
| 1989-1990 | E03 null; E41 and E49 against | holds | - |
| 1992 | what was fixed by design | needs a limit (E50) | 5 |
| 2273-2280 | reproduction of E41 and E49 | holds | - |

### 3.2 The other files

| File | Sentences on the nine entries | Verdict |
|---|---|---|
| `technical-report.md` | 7.1 text, table T16, 7.2 notes, grade tables, the worksheet | six places need a limit (pairs 6, 7, 11, 14, 17 and the table row of E50); the grades and the worksheet are historical records and stay |
| `argument-map.md` | none, by name or by content | nothing to change |
| `argument-nodes/` (20 files) | none; they cite X1-X8 and, in C02 and C18, E02, E31 and E32 | nothing says too much |
| `README.md` | 167 (E41, 771 untested of 1,596) and 170 (E49, Linux) | both hold |
| `assertionoutline.md`, `counterarguments.md` (generated) | none | no source file to change |
| `experiments.md` (not in the brief) | notes on E41 and E50 | two limits, pairs 8 and 12 |

**A gap, not an overclaim.** The nodes C05, C13, C14 and C16 do not mention the RC1 entries that bear on them (E50; E41, E59 and E64; E11; E03). C13 is the claim whose grade fell.

### 3.3 `mgchart-manuscript.md`

Searched for all nine names, for "RC1" and for the build number: 0 hits (ran). Searched by content (swing, composite, relation, grammar, repair, hint, rule set, note list and more): no hit describes one of the nine (read).
The paper was then read in full, and its summary sentences were held against its own later sections.

| Place | What it says | Its own later section | Pair |
|---|---|---|---|
| Abstract | the layer is designed to report what it cannot play; the old dialect did not | 2.2 and 5.6 list cases where today's layer stays silent | 20 |
| Abstract | "the same reader drops none of 2,184" lines | 5.2: the same simulation, not the reader | 21 |
| Introduction, claim 1 | no claim of "no silent loss" is made, because a trace is missing | 2.2: silent cases are known | 22 |
| Contributions | the rule "takes effect or is reported" | 2.2: it does not hold everywhere | 23 |
| Contributions | "a measurement" of the loss | 5.1: a simulation | 24 |
| Introduction, second result | eight titles reached 90 | 4.7: none does in the official reading (the abstract says so) | 25 |
| 5.2, heading | "the same reader" | the same simulation | 26 |
| 7, conclusion validity | the result rests on 8 titles | 4.7: 0 of 13 steps in the official reading | 27 |
| 8, related work | an oracle from the format documents, outcomes frozen before the export | 5.4: the newest document describes the program as built; nothing is frozen or exported yet | 28 |
| 8, related work | the documents leave 17 of 50 undefined, "no written answer yet" | 5.5: a reference exists since then, with eleven wrong places | 29 |
| Appendix A | 0 of 2,184: "defensible" | the row above it says "defensible (simulation)" | 30 |

## 4. Listed only: "Consequences fixed before the runs"

These sentences in `manuscript.md` (1103-1110) are never changed. They would need a limit if they could be:

- "The seven components are ...": known from stored test tables, not from this run (pair 10 says it in the table).
- "Reasons C13-R1 and C20-R2 are narrowed to the metrics and engines whose relations hold": the part on 24 songs was not run, so "hold" means on generated cases.
- "E49: reason C01-R2 is narrowed until the parser is fixed": the parser was right, as the table says.

## 5. Two sentences on E59, outside the nine

E59 was scored again today on common metrics (0.167, 0.366 and 0.982). Line 159 still says "above all 24 test songs", and line 1837 says that the check was "never computed". Pairs 18 and 19.
Lines 1186 and 2082 say only that the patterns were placed above real songs in E59. That is the registered result, and it holds.

## 6. Proposed pairs

Each old text occurs once in its file, and no pair adds or removes a line. Files are in `docs/lab/paper/`.

**1. E50, `manuscript.md`**

```text
OLD: one, E50, also meets the rule registered to count against it.
NEW: one, E50, also meets the rule registered to count against it, and only 3 of its 83 error codes could show a difference in its main comparison.
```

**2. E50, `manuscript.md`**

```text
OLD: the other 80 did not change. The measure is also narrower than registered:
NEW: the other 80 did not change, and could not: the repairer uses a hint only when it reads "did you mean X?", and none of their items had such a hint (counted in the recorded calls on 2026-12-23). The hint arm also gets the message text, which this repair needs and the location arm does not get. The measure is also narrower than registered:
```

**3. E50, `manuscript.md`**

```text
OLD: it meets its criterion and its registered falsifier at the same time (below).
NEW: it meets its criterion and its registered falsifier at the same time, and 80 of its 83 codes could not change (below).
```

**4. E50, `manuscript.md`**

```text
OLD: 3 of 83 codes changed; E39 labels the sign mixed
NEW: 3 of 83 codes changed, the only three with a hint that the repairer can use; E39 labels the sign mixed
```

**5. E50, `manuscript.md`**

```text
OLD: *Fixed by design:* E11, E34, E36 and E60, and E65's count of silent fallbacks.
NEW: *Fixed by design:* E11, E34, E36 and E60, E65's count of silent fallbacks, and the zero of 80 of the 83 codes in E50's main comparison.
```

**6. E50, `technical-report.md`**

```text
OLD: Hints changed 3 of 83 codes, each from 0 to 1.0:
NEW: Hints changed 3 of 83 codes, the only ones whose hint the repairer can use (it must read "did you mean X?", so the other 80 could not change), each from 0 to 1.0:
```

**7. E50, `technical-report.md`**

```text
OLD: 3 of 83 codes changed, each from 0 to 1.0;
NEW: 3 of 83 codes changed, each from 0 to 1.0, and the other 80 could not;
```

**8. E50, `experiments.md`**

```text
OLD: 31 of its 83 codes rest on one item (2026-12-23).
NEW: 31 of its 83 codes rest on one item, and only the 3 codes whose hint reads "did you mean X?" could change (2026-12-23).
```

**9. E41, `manuscript.md`**

```text
OLD: 73 were not checked (E41).
NEW: 73 were not checked (E41); only generated cases were used, because the planned part on 24 songs was not run.
```

**10. E41, `manuscript.md`**

```text
OLD: 7 engine components also failed the transposition relation |
NEW: 7 engine components also fail the transposition relation; this was read from the stored tables of the program's own tests (a test keeps them equal to computed ones), not measured in the run |
```

**11. E41, `technical-report.md`**

```text
OLD: engine components fail transposition: `bi_contrary_to_lead`
NEW: engine components fail transposition in the stored tables of the program's own tests, which the entry read and did not measure: `bi_contrary_to_lead`
```

**12. E41, `experiments.md`**

```text
OLD: was not run: the command takes no song (2026-12-23).
NEW: was not run: the command takes no song. The engine results were read from the stored tables of the program's own tests, not measured in the run (2026-12-23).
```

**13. E49, `manuscript.md`**

```text
OLD: 0 crashes and 0 timeouts in 40,010 cases (
NEW: 0 crashes and 0 timeouts (only cases over 10 s count; the registered limit was 2 s) in 40,010 cases (
```

**14. E49, `technical-report.md`**

```text
OLD: 0 crashes or timeouts; 4 grammar sentences
NEW: 0 crashes or timeouts (only cases over 10 s count; the registered limit was 2 s); 4 grammar sentences
```

**15. E11, E41, E49, E50, E51, E36, `manuscript.md`**

```text
OLD: E49 counted 40,010 of 80,000 cases, E39 covered
NEW: E49 counted 40,010 of 80,000 cases and made 2,110 of 20,000 wrong texts, E41 did not run its part on 24 songs, E51 compared 5 of 24 songs, E50 got 1,308 items from 2,075 tries, E36 had 131 of at most 200 cases, E39 covered
```

**16. E11, `manuscript.md`**

```text
OLD: The pass values of E11 cannot differ by construction.
NEW: The pass values of E11 cannot differ by construction, and only 14 of its 48 pools had more than one metric that varied.
```

**17. E48, `technical-report.md`**

```text
OLD: by the rule-based critic (24 items) called
NEW: by the rule-based critic (24 items, two of them cut off at 64 findings) called
```

**18. E59, `manuscript.md`**

```text
OLD: patterns above all 24 test songs (E59).
NEW: patterns above all 24 test songs (E59; scored later on the 7 metrics that every item has, the patterns still win more often than they lose, but not always).
```

**19. E59, `manuscript.md`**

```text
OLD: guards of E10 and E59 were never computed,
NEW: guards of E10 and E59 were not computed in the runs (a later exploratory count on common metrics stands in E59's row),
```

**20. chart paper, `mgchart-manuscript.md`**

```text
OLD: play, and the legacy dialect (CHART 1) measurably did not.
NEW: play (in known cases it still stays silent, section 2.2), and the legacy dialect (CHART 1) measurably did not.
```

**21. chart paper, `mgchart-manuscript.md`**

```text
OLD: The same reader drops none of 2,184 control
NEW: In the same simulation, the reader drops none of 2,184 control
```

**22. chart paper, `mgchart-manuscript.md`**

```text
OLD: the current dialect is not made; it needs
NEW: the current dialect is not made: silent cases are known (section 2.2), and the claim needs
```

**23. chart paper, `mgchart-manuscript.md`**

```text
OLD: directive either takes effect or is reported (section 2). <!--
NEW: directive either takes effect or is reported, and the known cases where it does not hold (section 2). <!--
```

**24. chart paper, `mgchart-manuscript.md`**

```text
OLD: - A measurement of legacy-dialect loss, its positive control,
NEW: - A simulated measurement of legacy-dialect loss, its positive control,
```

**25. chart paper, `mgchart-manuscript.md`**

```text
OLD: never merged into one count (section 4.7).
NEW: never merged into one count (section 4.7). In the official reading, with the velocity term held at the parent's value, none of them reaches 90.
```

**26. chart paper, `mgchart-manuscript.md`**

```text
OLD: ### 5.2 Positive control: the same reader on scripted edits
NEW: ### 5.2 Positive control: the same simulation on scripted edits
```

**27. chart paper, `mgchart-manuscript.md`**

```text
OLD: rests on 8 titles, all threshold-adjacent [after parity].
NEW: rests on 8 titles, all threshold-adjacent [after parity], and none of them reaches 90 in the official reading (section 4.7).
```

**28. chart paper, `mgchart-manuscript.md`**

```text
OLD: from its format documents, with expected outcomes frozen before the export.
NEW: from its format documents (the newest describes the program as built, section 5.4), with expected outcomes to be frozen before the export.
```

**29. chart paper, `mgchart-manuscript.md`**

```text
OLD: leave 17 of 50 directive ids undefined, so part of the conformance question has no written answer yet.
NEW: of 2026-12-17 leave 17 of 50 directive ids undefined; the reference written since then had eleven wrong places on 2026-12-23 (section 5.5).
```

**30. chart paper, `mgchart-manuscript.md`**

```text
OLD: steps.tsv snapshot f1ecb3c2 (786 steps) | defensible |
NEW: steps.tsv snapshot f1ecb3c2 (786 steps) | defensible (simulation) |
```

## 7. Checks

- **Ran.** All 30 pairs on scratch copies of the four files: every old text found once, line counts equal (2,480, 3,150, 1,481 and 1,294), `check_tables.py` 0 problems.
  `number_lineage.py` gives the same result on the changed chart paper as on the present one.
- **Ran.** The E50 script on the 7,494 recorded files; E49's counts (2,110 wrong and 17,900 right texts) and E50's 1,308 items in 83 codes, 31 of them with one item, from the run's own files.
- **Read.** The run notes (`deviations.md` in the run folder) of all nine entries. They hold the 10-second limit of E49, the stored tables of E41 and the message text of E50.

## 8. What was not read or run

- `technical-report.md` was searched by name and by content, not read in full. Read there: 7.1, the notes of 7.2 and 9.5.
- `manuscript.md`: read are the abstract, Sections 1, 5.9, 6.1 in part, Slots D, E and H, and Sections 7, 8 and 9. The rest was searched by name and by content.
- Whether the seven engine parts of E41 fail today was not tested. No run was repeated, and no registered outcome was computed again.
- The run notes of the other entries were not compared with the papers. Three of these nine held a limit that no paper names, so the others are worth the same look.
- The run notes of E41 also say that its control is the program's own test metric. No sentence in the papers says otherwise.

## Second reading by the research lead (2026-12-23, 06:33 EST)

- **E50:** counted again. Only `mgl.arr.unknown_instrument`, `mgl.sem.unknown_engine` and `mgl.sem.unknown_reference` stand beside "did you mean" in the recorded calls, and they are the only codes with a value other than 0. So more examples per code would not test hints better; a repairer that can use the other hints would.
- **E41 and E49:** the run's own notes say that the engine results come from recorded test tables, and that a case between 2 s and 10 s is not seen.
- **Chart paper:** pair 25 agrees with line 741 (0 of 13 in the official count).
- All 30 pairs are applied. Table, number and key checks pass. No registered outcome was changed.
