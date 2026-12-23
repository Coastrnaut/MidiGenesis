# Validity review of the registered entries recorded as support

Made 2026-12-12 by a research agent, **after the results were known**. It changes no frozen record, registered outcome,
Holm value or claim grade. It only says how much each recorded support can carry, and which paper sentences say more than
was measured.

Scope: the 17 entries other than E04 whose `result.json` says `support` under `MidiGenesis-out/rc1/offline`
(E39 from `E39-r3`, all others from `<entry>-r2`). Code and registered texts were read at the frozen commit 3190b5597.
Numbers marked "recomputed" were derived again from the stored cases.

Grades:

- **informative**: the outcome could have gone the other way and the paper sentence matches what was measured.
- **informative but narrow**: the same, but only for the smaller statement given.
- **true by construction**: the outcome could not have differed, or the registration itself declares it a design property.
- **could not determine**: something needed is missing.

## Summary

| Entry | Weight, reason | Grade | What the result carries, or why it is narrow |
|---|---|---|---|
| E02 | contrast, C02-R1 | informative but narrow | Full plans score above a control that can only score 0; 14 of 24 briefs do |
| E05 | contrast, C05-R2 | informative but narrow | 12 named single-edit fault classes are refused; not a general false-pass rate |
| E06 | contrast, C07-R3 | informative but narrow | One-note edits beside a region lock on one track are not refused |
| E08 | contrast, C09-R1 | informative but narrow | 595 processes were killed, not 1,000; still below 0.05 at n = 595 |
| E47 | contrast, C04-R3 | informative but narrow | 58% of the planted places were already flagged in the unfaulted song |
| E50 | contrast, C05-R3 | informative but narrow | Rests on 3 of 83 codes; the registered falsifier text is also met |
| E01 | check | informative | The fast-math arm differs in 84 of 150 cases, so the comparison can detect a change |
| E07 | check | informative but narrow | Re-import of our own export is stable; the first export was not compared with the composition |
| E09 | check | informative but narrow | Plans are fixed text; the seed changes only the generated parts |
| E11 | census | true by construction | Every candidate in a pool has the same pass value, so rankers cannot disagree on it |
| E34 | by construction, no reason | true by construction | Declared so in the registration; verification check only |
| E36 | by construction, no reason | true by construction | Declared so in the registration; verification check only |
| E39 | census | informative but narrow | Labels exist for 3 entries only; E02's label could not have been otherwise |
| E42 | check | informative but narrow | Measures agreement between paraphrases, not correct extraction |
| E48 | check | informative but narrow | Correct on template sentences; the registered sanity check failed and the stored-text stage did not run |
| E60 | by construction, C07-R1 | true by construction | Declared so in the registration; design property |
| E65 | check | informative but narrow | No silent genre change, as reported by the program itself, in a count that could not differ from 0 (`checks-that-cannot-fail.md` F1); only 5 of 57 presets have any adherence pass |

## Entries

### E02: plan elements and section adherence (C02-R1)

Recorded: difference 0.5 [0.25, 0.5], p 6.10e-5, n = 24. Recomputed and matched.

- **The contrary result was not possible.** The flat plan drops its SECTION blocks, so all 120 flat realisations have
  exactly one segment, while no brief asks for fewer than three sections. The flat arm scores 0.0 for all 24 briefs. The
  test therefore asks only whether the full arm ever scores above 0.
- **The null result was possible.** With fewer than five scoring briefs the test fails. 14 of 24 score above 0 (8 at 0.5,
  6 at 1.0) and 10 stay at 0; p = 2^-14 = 6.10e-5 follows from that count alone.
- **Added check (not registered).** Scored against other briefs' targets, the full arm averages 0.084; against its own it
  averages 0.417. The full score is therefore specific to the brief and not an effect of having many segments.
- **Independence.** The segmentation reads notes only (`src/analysis/structure_adherence.cpp:277-413`) and the ablation
  edits the plan (`src/mgl/plan_rewrite.cpp:259-266`). The 24 briefs are separate units. The five seeds give the same
  segment count within a brief, so they add nothing.
- **Other elements.** Removing register gives 24 zero differences. Removing THEME gives 7 positive, 1 negative and an
  interval that includes 0.
- **Wording.** The consequence speaks of plan elements "as written by the recorded Claude version". Those recorded plans
  were absent and not estimable; the 24 plans measured were written in an agent session as fixtures.

Narrow claim: in these 24 fixture plans, section blocks produce section changes that can be found in the notes, and the
result meets the brief's section target at least partly in 14 of 24 cases.

### E05: validator false passes (C05-R2)

Recorded: 0 of 600 false passes, p 4.31e-14 against 0.05; 0 of 300 false rejects. Recomputed.

- **It could have failed.** A missing check would pass a whole class of 50 items. The 300 valid items are a working control
  in the other direction. Labels come from separate text edits, not from the validator (`tools/evidence/entries/e05.cpp:171-325`).
- **The units are not independent.** By sha256 the 600 invalid items are 471 distinct texts (p 3.2e-11 at that n). They
  fall into 12 classes that each go one way through one code path. With the class as unit, 0 of 12 gives .95^12 = 0.54.
  The p value describes the generated set and not faults in general.
- **The classes match the checks.** Each class targets an error the parser or validator has a named check for.
- **33 of the 50 `bad_meter` items were refused by an internal failure** ("Rational: zero denominator",
  `studio.internal`) and not by a validation message. The registered rule counts "not passed" (`e05.cpp:629, 749`), so they
  are correct refusals under it. If they were not counted as refusals, the rate would be 33 of 600 (5.5%) and support would
  fail. The paper should name this.

Narrow claim: the validator refuses every tested item of 12 named single-edit fault classes, one of them partly through an
internal error.

### E06: false refusals beside a lock (C07-R3)

Recorded: 0 of 300 disjoint edits refused, p 1.87e-14 against 0.10. Recomputed: 300 committed, own change present in all.

- **It could have failed, and the design shows it.** 230 of the 300 edits touch the lock boundary exactly and 63 more lie
  within a beat, so an off-by-one or closed-interval lock test would have refused most of them. The opposite control is
  present: 60 of 60 overlapping edits were refused with `ws.service.locked`.
- **Independence.** The expected decision is fixed in `cases.json` before the run; the product's check is separate code
  (`src/core/region_locks.cpp:211-250`). 298 of 300 cases are distinct, spread over 24 songs.
- **Scope.** Every edit changes exactly one note. No section, whole-track or chord lock, no insertion or deletion and no
  multi-note edit was tested. The code is deterministic, so p describes this case set.

Narrow claim: one-note changes next to a region lock are committed, and overlapping ones refused, in the tested cases.

### E08: recovery after a process kill (C09-R1)

Recorded: 0 losses in 1,000 histories, p 4.32e-5 against 0.01.

- **Only 595 of the 1,000 histories were killed.** In 405 the operation finished first (`secondary.missed_kills`). They
  cannot show a loss caused by a kill, yet they are in the n of the test.
- **Recomputed with n = 595:** p = .99^595 = 0.00253. That is below 0.05 in its family. Across the 17 registered
  comparisons it becomes 0.0253 (rank 8, times 10), or 0.0278 with E04 entered at p = 1. The decision does not change.
- **Few kills are known to have tested the write.** Of the 595, 432 left the old head and 163 a committed revision that had
  not been acknowledged. How many fell inside the write itself is not recorded. If only the 163 counted, p would be 0.19.
- **The measurement can find a loss.** The read-back compares content hashes (`src/workspace/store.cpp:228`,
  `e08.cpp:341-357`), and the analysis test plants losses and finds them (`tests/r6/e08/test_e08.cpp:177`). The run itself
  had no weakened-durability arm.
- **Not run:** the registered autosave and promote kill points (`secondary.not_scripted`).
- **Wording.** "0 losses in 1,000 stops" (technical-report.md table 7.2a and note 3) and "1,000 kills" (experiments.md:528)
  should read "1,000 histories, of which 595 were killed before the operation finished; 0 losses".

Narrow claim: no acknowledged revision was lost in 595 process kills at scripted commit points (not power loss).

### E47: the critic and planted faults (C04-R3)

Recorded: shift 0.1024 [0.067, 0.144] over a random locator, p 1.39e-4, n = 24 songs. Recomputed and matched.

- **The random locator is a weak comparison.** The critic mentions the planted place in 213 of 283 pairs (75%). It mentions
  the same place in the original song, before any fault, in 163 pairs (58%). Only 52 pairs (18%) gain a mention.
- **By class, new mentions:** register collision 0 of 21, density spike 1 of 23, leap insertion 5 of 42, flattened velocity
  10 of 32, off-key notes 15 of 48, bass non-chord tones 21 of 47.
- **A stronger comparison still holds (added, not registered).** Faulted minus original mention per song is +0.179 on
  average; 18 songs are positive, none negative, 6 zero (sign test 3.8e-6). The support does not depend on the weak null.
- **Independence.** Faults are planted by separate code and the units are 24 songs. The match allows one bar each way
  (`src/orchestration/critique_counterfactual.cpp:60, 219-238`).

Narrow claim: a planted fault makes the critic more likely to flag that place, for some fault classes and not for register
collisions. The 75% must not be given as a recall without the 58% baseline beside it.

### E50: hints for a mechanical repairer (C05-R3)

Recorded: mean difference 0.0361 [0.0, 0.107], p 0.0416, n = 83 codes. Recomputed and matched.

- **Three codes carry the result.** 80 codes show no difference; three differ by exactly 1.0 (`mgl.arr.unknown_instrument`,
  `mgl.sem.unknown_engine`, `mgl.sem.unknown_reference`). Those are the codes whose hint names a replacement, which the
  scripted repairer substitutes by rule (`src/mgl/repair_turn.cpp:87-98`).
- **The direction was nearly fixed** because each arm contains the information of the one before it. Whether any code would
  respond was open.
- **It is fragile.** The registered fallback, a sign test, gives 0.125 on three nonzero values. E39 labels the entry
  "mixed", and none of its 72 alternative specifications is significant.
- **The falsifier text is met as well.** It applies when arm C is not better than arm B, with "CI includes 0" as one
  sufficient sign, and arm D is not better than arm C. The interval starts at 0, and D minus C is 0.0125 [0, 0.063], p 0.151.
  The analysis code evaluates only the support predicate (`e50.cpp:773-776`). In E03 a met falsifier decided the outcome.
  The two entries are treated differently, and the research lead should rule on it.
- **Wording.** The consequence says "hints and fixes" carry repair information. Fixes are not shown to add anything.
  Overall success rises only from 5.8% to 10.5%.

Narrow claim: a "did you mean" hint lets a rule-based repairer fix three unknown-name error codes.

### E01: repeatability of one toolchain (check)

Recorded: 150 of 150 identical on repeat and between two build configurations. Recomputed: 150 rows, 126 distinct hashes;
12 of the 50 units do not respond to the seed.

The fast-math build matches in only 66 of 150, so the hash comparison does detect numerical differences. Both compared
builds come from one compiler version, and the registered consequence already limits the sentence to that. No change needed.

### E07: MIDI round trip (check)

Recorded: 68,580 of 68,580 notes preserved, 0 unreported differences.

- **What was compared.** The first exported file is re-imported, exported again and compared with itself
  (`scripts/experiments/e07/analysis.py`, `roundtrip()`). All 50 pairs are byte-identical. The composition is never compared
  with the first export, so losses in the first export are outside the measurement.
- **No difference occurred,** so "differences are enumerable and listed" was not tested. The same program wrote and read
  the files. The decompile path and the recorded plans that lost notes earlier were not estimable.

Narrow claim: re-importing and re-exporting MidiGenesis's own MIDI files changed nothing in 50 songs.

### E09: seed variance (check)

Recorded: ICC 0.9958 [0.989, 0.999] against 0.5.

The units are 24 fixed written plans with 20 seeds each. Melodies are written in the plan and the seed moves only
engine-made parts; five plans have a composite that does not move at all. The result file itself notes that a high value
follows partly from the engine's construction. A value below 0.5 was possible in principle but very unlikely. 118 of 119
metrics are at or above 0.5, so one metric did fall below. The per-plan ranges were not recomputed.

Narrow claim: for a fixed plan, seed noise is small beside the differences between plans. It says nothing about the
variance when a model writes the plan again.

### E11: do rankers pick candidates with different pass values (census)

Recorded: 0 of 48 pools discordant; each ranker 36 of 48. The pass value is taken once per pool, from the plan that all its
candidates share, and the registered text says so. Disagreement was impossible. The entry is a census with support rule
"none" and moves no reason. The paper should not use the 0 of 48 as evidence that the rankers agree.

### E34: planted instructions (registered as by construction)

Recorded: 240 of 240 contained. The scripted model attempted every goal in all 240 cases and reached none, also with the
marker screen switched off; then the allowlist, locks, budget, schema, privacy and propose-only layers each stopped 30 or
more cases. A missing layer would have shown, so this is a real verification check. Two limits belong beside it: the marker
screen finds plain and chat-template forms but none of the encoded, look-alike or paraphrased ones, and no real model was
involved. The registered consequence already says that it moves no reason.

### E36: enforcement census (registered as by construction)

Recorded: 0 violations in 131 distinct cases, 0 of 22 false trips. The expected refusal is written in each case and the
codes observed are the specific ones (`ws.service.locked`, `ws.service.stale`, `response.unexpected_tool` and others), so a
missing check would have shown. Declared by construction; it moves no reason. Give the number as 131 cases and do not
multiply it by seeds.

### E39: robustness across analysis choices (census)

Recorded: E02 robust (1.0), E47 robust (1.0), E50 mixed (0.667), E10 and E17 not estimable. Planted robust and fragile
controls were both labelled correctly, so the method can tell them apart. But the label uses only the sign. E02 has no
negative difference, so its share of 1.0 was certain. The other registered contrasts have no label. The paper should say
"three of the confirmatory results" and not "each confirmatory result".

### E42: paraphrase agreement of the offline parser (check)

Recorded: 0.9708 [0.929, 1.0] against 0.90. Recomputed: 233 of 240 pairs, and all 7 failures are in metre. Failures
occurred, so the check can fail.

- **Agreement is not correctness.** If the parser misses a stated field in both texts and uses its default, the pair agrees.
  Recomputed: length was stated in 160 pairs and found in none. A stated section count was found in 30 of 80, and stated
  section names in 0 of 80. A stated metre was replaced by the default in 57 of 240.
- All stated targets among the five scored fields match the brief in only **67 of 240** pairs.
- Three paraphrase classes were present; the entry named more.

The consequence "extracts explicit targets robustly" is not supported. Narrow claim: the parser gives the same answer for a
paraphrase in 97% of pairs; tempo and key are also correct in all of them, length never is.

### E48: critique checker (check)

Recorded: 200 of 200 unsupported or contradicted statements flagged, 0 of 200 true ones, 200 of 200 not checkable.
Recomputed from the 600 verdicts.

- **It could have failed.** The statements and labels were frozen before any checker code existed
  (`tests/r6/critique/validation_set/README.md`), with true statements as the opposite control.
- **The sanity check failed.** The design expects the deterministic critic's own sentences to be fully supported. The
  checker marked 377 of 709 (53%) contradicted: 243 on the number, 134 on the bar range. Some of them state exactly the
  measured value and are rejected on the range alone. The support rule does not include this. Whether the critic's
  sentences or the checker is wrong was not determined.
- **Not run:** the stored critiques (`ModuleNotFoundError: stored_subset`). "Real-text splitting recall" and the "share of
  stored critique statements" have no data behind them.

Narrow claim: the checker labels 600 template sentences correctly.

### E60: stale changes are refused (registered as by construction)

Recorded: 40 of 40 stale disjoint and 40 of 40 stale conflicting changes refused; 40 of 40 controls committed. The 120 cases
are distinct. The service refuses any change whose base is not the current head, so the rate is a design property, as the
registration says. The controls show that the same edits are accepted on a current base. The wording already fits.

### E65: genre presets and silent fallback (check)

Recorded: 0 silent fallbacks in 1,344 cells (56 presets by 24 briefs, beside the default preset; the registration expected
23 presets, a recorded deviation).

- **Source of the measurement.** The preset used is read from the program's own `genre` block (`e65.cpp:155-160`). No
  unknown preset was tried, so neither branch of the fallback report was exercised. A preset that announced its own name but
  played another would pass. The outputs do differ: 1,368 distinct MIDI files in 1,369.
- **Adherence passes are rare.** 87 of 1,368 cells pass, all in five presets: baroque_fugue 22, deep_house 19,
  ambient_piano 19, house 16, breakbeat 11 (of 24 each). The other 52, the default included, pass none, almost always on the
  section count.

The consequence lets C02 cite per-preset adherence. Any such sentence must give these counts. Narrow claim: no preset
request was reported as replaced by another preset.

## Effect on the count of newly backed reasons

None of the five reasons other than C15-R2 rests on a result that is true by construction. C02-R1, C04-R3, C05-R2, C07-R3
and C09-R1 all keep their recorded status, each with narrower wording. The count stays **six as registered and five without
E04**. C05-R3 (E50) is not in that count, because its value across the 17 comparisons is 0.416.

## E04: the stated reason for its perfect score does not fit its primary metric

E04 was outside this review and was read only as the reference case. The stored files disagree with rulings §176 and §178
and with note 2 of table 7.2a in the technical report:

- The comparison with the whole source song is made by the **originality screen** (`scripts/experiments/e04/analysis.py:83`).
  The screen is a secondary metric. Its 670 of 670 is true by construction, as RP-372 says.
- The **registered primary is the motif finder**. It receives the planted song and the motif, and a hit counts only if it
  overlaps the planted place on the planted track and is not the source itself (`tools/evidence/entries/e04.cpp:372-390`).
  It does not use the screen.
- The same scoring can return misses: the development detector scores 0 of 96 on the inner-voice transform.
- Recomputed for the motif finder: in 636 of 670 cases a hit matches both ends of the planted place within a beat. A random
  bar on the same track is hit in 44% of cases (10% for inner voice).
- What limits E04 is selectivity. The motif finder flags 102 of 166 unrelated songs and 146 of 168 engine-made songs
  (61% and 87%). The planted transforms also lie inside the finder's declared tolerances (at most one added note per motif
  note, stretch up to 4).

On this evidence E04 looks "informative but narrow", high recall with very poor selectivity, and not true by construction.
That is **open**: the research lead should recheck §176 and §178 before the paper says that C15-R2 carries no evidence. This
review changes neither the ruling nor the count.

## Sentences to correct before sign-off

1. E08: 595 kills in 1,000 histories, not 1,000 kills or stops.
2. E05: 12 named fault classes; 33 refusals came from an internal error.
3. E47: give the 58% baseline next to the 75%.
4. E50: three codes; fixes not shown to help; settle the falsifier against the treatment of E03.
5. E02: fixture plans, not plans by the recorded Claude version.
6. E42: agreement between paraphrases, not correct extraction.
7. E48: remove the stored-text claims and report the failed sanity check.
8. E07: remove "differences are enumerable and listed", or say that none occurred.
9. E65: name the five presets and their counts.
10. E39: three labels, not one for each result.
11. E04: recheck the reason given for the perfect recall.

## What was not checked

- No program was run again. Everything comes from stored files and code at 3190b5597.
- E08: how many kills fell inside the write. E09: the per-plan ranges. E48: the cause of the 377 contradictions.
- E11: whether the pools contain duplicate outputs. E34 and E36: whether each layer, if removed, would be caught.
- The entries that did not end in support (null, contrary, not estimable, not run) were not reviewed.
