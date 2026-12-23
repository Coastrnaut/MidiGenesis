# Were all consequences applied that were registered before the runs?

Group R89, 2026-12-23. Plan first (section 8), committed before any result was written here.
"Ran" = counted by a script of this group, "read" = read in a file, "inferred" = concluded. No paper was edited. Section 6 holds 16 old/new pairs.

## 1. Answer in brief

- **Mostly yes. The one clear gap in a counted reason is E02 (C02-R1), and it looks like E47.** E02 meets its criterion. But its registration lists "its off-target effects exceed the margin" under *contrary*, with the
  consequence "the element's role is questioned in the paper". At least one side effect of the flat plan and four of the plan without themes lie wholly beyond the margin (ran). No paper questions the role of an element, and none says
  that this condition is registered. **This needs a ruling** (section 3).
- **E50's label "mixed" is given without the choice that causes it.** The registration of E39 asks for it. None of the 72 variants of E50 has a two-sided p below 0.05; no paper says so.
- **Four of the metrics shown as "pass" in Table 6 (X6) are on E64's list "invalid until fixed".** The table has no pointer to that.
- **None of the 154 metric cards on `origin/main` mentions E64** (ran). That is a task for engineering. The 7 engine components that failed in E41 already have an engineering item (MG-884).
- Controls: E47 came out "applied since today", E50 "both met", as expected.

## 2. The seven entries that met their criterion

| Entry | Condition that would weaken the result | Met? | Applied in the papers? |
|---|---|---|---|
| E02 | Contrary, part 1: removing an element raises adherence | Not for sections (0 of 24 songs) or register (24 of 24 equal). Themes: fell in 7, rose in 1, equal in 16 (ran) | Themes: no. Pair 2 |
| E02 | Contrary, part 2: side effects exceed the margin | **Met on both readings** (section 3) | **No.** The technical report gives counts, the manuscript nothing. Pairs 1-4 |
| E02 | Support text: "name each element's off-target effects"; drop per element as a construction check | Names are in the result file. Check: register moved as expected in 20 of 24, themes in 3 of 24 (ran) | No. Pair 2 |
| E04 | Falsifier types; refusals; false positives | No falsifier type for the motif finder; 2 refusals | Yes: refusals as misses, false positives and intervals are stated |
| E05 | Contrary | Not met (0 of 600) | Nothing to apply; internal errors stated |
| E06 | Lost edits; disjoint refusals | Not met (0 of 990; 0 of 300; upper bound 0.0126) | Nothing to apply; the clash check that never ran is stated |
| E08 | Lost commits | Not met (0) | Nothing to apply; "not power loss" is stated |
| E47 | Contrary: "keeps flagging fixed ones" | Met (161 of 213) | **Yes, since today** (ruling 258). One table row still says "none". Pair 9 |
| E47 | "Per-class recall and persistence are described with intervals" | Values are in the result file | Intervals are missing. Pairs 10-11 |
| E50 | Falsifier, both parts | Both met (interval includes 0; D not better than C, p 0.151) | Yes |
| E50 | Contrary: lower success or added collateral change | **Not met** (ran over 5,232 recorded replies): 0 items lost; the 61 changed replies equal the proposed fix exactly | Could be said. Pairs 7-8 |
| E50 (E39) | "Mixed labels are reported per primary with the choice dimension that moves the effect" | Mixed | Label yes, dimension no. Pairs 5-6 |

## 3. For the research lead: E02

Registered (experiments-r6.md, contrary): "Removing an element raises brief-level adherence, or its off-target effects exceed the margin: reported; the element's role is questioned in the paper." The margin is 0.05.
The file does not say whether "exceed" means the estimate or the whole interval. Values are full plan minus shortened plan with the 90% interval (ran).

| Removed | Measures not shown unchanged | Estimate beyond 0.05 | Whole interval beyond 0.05 |
|---|---|---|---|
| Sections (the primary contrast) | 4 of 26 | 2 | 1: `rhythm.density_consistency` -0.116 [-0.175, -0.075] |
| Themes | 8 of 25 | 6 | 4: `arrangement.density_balance` 0.287 [0.230, 0.338], `arrangement.instrumentation_coverage` 0.250 [0.225, 0.292], `rhythm.diversity` 0.099 [0.051, 0.133], `arrangement.polyphony` 0.080 [0.065, 0.094] |
| Register | 0 of 26 | 0 | 0 |

- **Reading A, as in E47:** the condition is met, so the role of the section blocks (and of the themes) is questioned. C02-R1 stays counted, but only as "full plans score above flat plans on form". Pairs 1 to 4 are written for this reading.
- **Reading B:** a flat plan must change the density over the song, because sections carry different densities. The effect is then part of the element, not a side effect. In that case drop pair 4 and the last two sentences added by pair 1.
  But the registration put this measure among the off-target ones, so B has to be stated as a judgement made after the run.
- `arrangement.polyphony` is itself on E64's list "invalid until fixed", so three of the four theme effects rest on measures without that mark (ran).
- Both readings leave the names and the theme result to be reported (pair 2). The outcome of record does not change.

## 4. The other entries with a run

| Entries | Finding |
|---|---|
| E64, E41 | Narrowings of C13-R1 and C20-R2 are applied, and E64's 39 metrics are named. **Gap:** `melody.phrase_development`, `melody.leap_recovery`, `melody.stepwise_ratio` and `melody.motif_recurrence` still read as passed in Table 6; interval entropy and gap fill are on the list too. Pairs 12-13 |
| E17 | Null text: "Seams described as unmeasured benefit". No paper claims a benefit, but none uses the wording. Pairs 14-15 |
| E07 | 0 unreported differences, but also 0 reported ones: whether a difference would be listed was not tested. Pair 16 |
| E01, E03, E09, E10, E34, E36, E42, E48, E49, E51, E59, E60, E65 | What was triggered is applied or stated (E03 "claim limited", E10 "guards show no difference", E48 by ruling, E49 C01-R2 narrowed, E51 void rule, E59 no quality wording). Nothing further found |
| E11 | Whether its contrary text applies cannot be told: the run made no comparison with the paper |
| E13, E14, E29, E31, E35, E46, E56, E57, E58 | Not estimable: no consequence follows. Slot H names them |
| E15, E26, E32, E44, E52 | Not run, or no result of record: no consequence follows |

Exclusions and shortfalls against the stopping rules (E04 2, E47 5 of 288, E50 767 of 2,075; E36, E41, E49) are stated in the papers.
The sentences under "Consequences fixed before the runs" in the manuscript were not touched. No pair changes them.

**For engineering (proposal only):** (1) add E64's list to the metric cards; `melody.leap_recovery`, for example, has no mark. (2) The E50 field `collateral_proxy`
is the share of replies *equal to the fix* (A 0.134, D 1.0), so a high value means *less* collateral change; its name says the opposite.

## 5. Check of the method

- **Controls:** E47 "applied since today" and E50 "both met": as expected.
- **Attack 1, E59 "removed from quality wording":** every line with "composite" in the manuscript and the technical report was read. Held.
- **Attack 2, E64 "marked invalid until fixed":** **did not hold.** Table 6 and the cards carry no mark.
- **Attack 3, E41 "marked failed on their cards":** held for the 8 metric results. Engine components have no metric card. A first search for one name suggested that the 7 were recorded nowhere; a search for all seven found them named in MG-884, so that finding was dropped.
- **Attack 4, E50's narrower measure might hide damage:** compared the hash of every reply between arms. Held.
- **Pairs:** `registered-consequences-applied/pairs.py` found each old text once, in the papers of origin/research/paper at 3f1328139f. On scratch copies the line counts are equal and `check_tables.py` reports 0 problems (ran).

## 6. Proposed pairs

**1. E02, `manuscript.md`**

```text
OLD: it still passed in 23 of 23 songs after the notes of two sections had been exchanged.
NEW: it still passed in 23 of 23 songs after the notes of two sections had been exchanged. Removing the section blocks also changed something they are not meant to control: the note density became more even (0.116, registered margin 0.05). Removing the themes changed four such measures beyond the margin (density balance, instrument coverage, polyphony, rhythm diversity). The registration lists side effects beyond the margin as a contrary result that puts the role of the element in question. So E02 does not show that the section blocks act on form alone.
```

**2. E02, `technical-report.md`**

```text
OLD: against the margin of 0.05, a flat plan changed 4 of 26 other measures and a plan without themes 8 of 25 (named in `secondary.offtarget_effects`);
NEW: against the margin of 0.05, 4 of 26 other measures could not be shown unchanged in a flat plan and 8 of 25 in a plan without themes (named in `secondary.offtarget_effects`). With the whole 90% interval beyond the margin (full plan minus shortened plan): without sections `rhythm.density_consistency` -0.116; without themes `arrangement.density_balance` 0.287, `arrangement.instrumentation_coverage` 0.250, `rhythm.diversity` 0.099 and `arrangement.polyphony` 0.080. The registration lists side effects beyond the margin as contrary: the role of the element is in question. Without themes, form adherence fell in 7 of 24 briefs and rose in 1 (raw p 0.023, one-sided), although the theme measure itself moved as expected in only 3 of 24 (check for `REGISTER`: 20 of 24; every flat plan declares one section). Only one of three repetition measures told a looped section from the planned form (separation 0.68; the others 0.57 and 0.50);
```

**3. E02, `experiments.md`**

```text
OLD: It reads only the number of notes per channel and bar, not pitch or rhythm (2026-12-23). Strata
NEW: It reads only the number of notes per channel and bar, not pitch or rhythm (2026-12-23). Its registration lists side effects beyond the margin of 0.05 as contrary: one measure lies beyond it without sections and four without themes, so the role of the removed element is in question (2026-12-23). Strata
```

**4. E02, `manuscript.md`**

```text
OLD: (k) E47 meets its criterion, but it also keeps
NEW: (k) E02 meets its criterion, but removing the section blocks also changed the evenness of the note density beyond the registered margin, which its registration lists under "contrary". So the role of the section blocks is in question: E02 backs only that full plans score above flat ones on form. E47 meets its criterion, but it also keeps
```

**5. E50 and E39, `manuscript.md`**

```text
OLD: E50 0.667 (72, labelled mixed);
NEW: E50 0.667 (72, labelled mixed: in 24 of the variants that keep the codes without a difference, the estimate is exactly 0, and none of the 72 variants has a two-sided p below 0.05; the registered one-sided t test is not among them);
```

**6. E50 and E39, `technical-report.md`**

```text
OLD: same-sign share: E02 1.0, E47 1.0, E50 0.667;
NEW: same-sign share: E02 1.0, E47 1.0, E50 0.667 (mixed: in 24 of the 36 variants that keep zero differences the estimate is exactly 0; no variant is negative); variants with a two-sided p below 0.05: E02 216 of 216, E47 72 of 72, E50 0 of 72 (the registered one-sided t test is not among them);
```

**7. E50, `manuscript.md`**

```text
OLD: that no error remains, not that the rest of the plan stayed unchanged.
NEW: that no error remains, not that the rest of the plan stayed unchanged. A count in the recorded calls (2026-12-23) shows that this does not affect the comparison: the hint changed the reply in 61 items, each time to exactly the text with the proposed fix, and in the other 1,247 items both arms returned the same text.
```

**8. E50, `technical-report.md`**

```text
OLD: The measure is "no error remains", narrower than the
NEW: In the 61 items where the hint changed the reply, the result is exactly the text with the proposed fix, and in the other 1,247 both arms returned the same text, so the hint added no other change (counted on 2026-12-23). The measure is "no error remains", narrower than the
```

**9. E47, `technical-report.md`**

```text
OLD: | E47 | C04-R3 | robust (share 1.0) | not available (E26 not run) | O-1, then M-3: holds | none |
NEW: | E47 | C04-R3 | robust (share 1.0) | not available (E26 not run) | O-1, then M-3: holds | none in the grade; the registered narrowing is applied (rulings §258) |
```

**10. E47, `technical-report.md`**

```text
OLD: of the 213, 161 were still named with the fault removed,
NEW: of the 213, 161 (0.756 [0.694, 0.809]) were still named with the fault removed,
```

**11. E47, `experiments.md`**

```text
OLD: so C04-R3 is narrowed (2026-12-23). The random baseline
NEW: so C04-R3 is narrowed (2026-12-23). Places named per kind of fault, with 95% Wilson intervals: notes off the key 48 of 48 [0.926, 1.0], bass notes outside the chord 47 of 48 [0.891, 0.996], inserted leaps 42 of 45 [0.821, 0.977], flattened velocity 32 of 48 [0.525, 0.783], density spikes 23 of 48 [0.345, 0.617], register collisions 21 of 46 [0.322, 0.598]. The random baseline
```

**12. E64 and X6, `manuscript.md`**

```text
OLD: Five of five testable pitch metrics passed, but leap recovery and phrase development failed the same test in the earlier study.
NEW: Five of five testable pitch metrics passed. RC1 later marked four of these five (all but the chord-tone ratio), and interval entropy and gap fill, as invalid until fixed, because they moved when a plan was first exported to MIDI (E64, Section 6.2); X6 compared MIDI files with each other, where the later control below found no such move. Leap recovery
```

**13. E64 and X6, `technical-report.md`**

```text
OLD: In summary: **5 of 5 testable pitch metrics passed** the known-groups test.
NEW: In summary: **5 of 5 testable pitch metrics passed** the known-groups test. RC1 later marked four of them (all but `harmony.chord_tone_ratio`), and `melody.interval_entropy` and `interval.gap_fill`, as invalid until fixed (E64, Section 7.1).
```

**14. E17, `manuscript.md`**

```text
OLD: so the choice under test hardly had an effect
NEW: so the choice under test hardly had an effect; a benefit at the section ends stays unmeasured, as the registration says for this outcome
```

**15. E17, `technical-report.md`**

```text
OLD: in 12 of 24 songs no section end had a cadence that could be judged, and these count as 0 in both arms |
NEW: in 12 of 24 songs no section end had a cadence that could be judged, and these count as 0 in both arms; a benefit at the section ends stays unmeasured |
```

**16. E07, `manuscript.md`**

```text
OLD: The first export was not compared with the composition itself.
NEW: The first export was not compared with the composition itself. The run met no difference at all (0 reported, 0 unreported), so it did not test whether a difference would be listed.
```

## 7. What was not read or run

- E43 and E63 are not_run, holdout_sealed. E26 has no run.
- Request logs, prompts and reply texts were not opened. For E50 only hashes and error counts were compared.
- No program was built or run again; all values come from the recorded files.
- The support and null texts of the entries in the third row of section 4 were compared with the papers by one reader only.
- The state of MG-884 (the 7 engine components) was not read.
- Three searches with `git grep` on `origin/main` broke the reading rule for this task: two filtered file names only after the search, one relied on git's exclude patterns. So a file with a closed name may have been searched. No such name or text appeared in the output, nothing on this page comes from one, and it was not looked into further.
- Claims beside the main one were checked in the three papers and by a search of six argument nodes, which name none of these runs.

## 8. Plan, written before the results

1. Entries: every offline entry with a run of record in `rc1/offline`. The two sealed entries are left out. E26 has no run.
2. For each entry the lines Stopping rule, Exclusion rules, Support predicate, Falsifier and the three "Back to the paper" lines of `docs/lab/round6/experiments-r6.md` are split into single conditions (every "or" and "and").
3. Each condition gets one of: met, not met, cannot be told. The value comes from `result.json` (and, where that is not enough, from the entry's own case files). Request logs, prompts and reply texts stay closed.
4. For each condition that is met: what must follow, and the line of `manuscript.md`, `technical-report.md` or `experiments.md` that does it. If none does: a pair, or both readings where the registration gives no number.
5. First E02, E04, E05, E06, E08, E47, E50 (criterion met). In the others, first the conditions that weaken a met result and the claims named beside the main one.
6. Expected in advance: E47 "applied since today", E50 "both met". If either comes out otherwise, the method is wrong.
7. Three conditions called "applied" are attacked: what would show that they are not?

## Second reading by the research lead (2026-12-23, 07:18 EST)

- **E02:** the counts and the five intervals were read again from the result file. Confirmed. Ruling 259: reading A.
- **E64 and Table 6:** the four pitch metrics, interval entropy and gap fill stand in E64's list `invalid_until_fixed`. Confirmed.
- **Not checked a second time:** the counts for E50 (61 and 1,247 replies) and E39 (72 variants), and the intervals of E47 per kind of fault.
- All 16 pairs are applied; in pair 12 the end of the sentence was completed. No registered outcome was changed.
- The two proposals for engineering are sent on: a mark for E64's list on the metric cards, and the name of the field `collateral_proxy`.
