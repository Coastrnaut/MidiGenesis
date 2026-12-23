# Does the argument map say what the results and the papers say today?

R92, 2026-12-23. Compared at fd673bdcdd: `argument-map.md`, the 20 files of `argument-nodes/`, the 20 `C##.json`
files (claim, reason text, argument, counterargument), `claim-evidence-matrix.csv` (counts only) and
`assertionoutline.md`, against `manuscript.md` and `technical-report.md`. Record: `result.json` of the RC1 entries.

## Short answer

**No.** The map stops at X8 in most places; the papers go on to RC1. Of 80 reasons:

- **14 are too strong:** the map claims more than the papers, or hides a limit that the papers state.
- **17 are behind:** a sentence is out of date, or a result for the reason is missing.
- **22 say the same,** but do not name an RC1 entry registered for the reason. No change is needed.
- **27 say the same.**

Most harmful is C13-R1. The map rests on X6, where five of five metrics passed; four of those five are now marked
invalid until fixed, and three RC1 results against the reason are missing. The papers are right in every case but one: technical report Table T2 says that no result used TENSION as a
control, and E03 did.

The map's own list of weak points is also out of date, in the other direction. It says that 36 reasons have only 2
verified links, that 35 have no direct link and that C04-R4 has no study. The matrix gives 1, 8 and 3 studies (ran).

## How it was compared

- **Too strong:** see above. A missing RC1 result counts here only if it narrows the reason.
- **Behind:** the map is out of date, but does not claim too much.
- The plan first counted every missing entry as "behind". That would have marked trivial gaps, so a registered entry
  that changes nothing in the reason is now listed apart. This was changed after reading, not before.
- *Ran:* outcome and main value of every `result.json` in `rc1/offline` (all agree with the papers' tables), the matrix counts,
  all tests of the pairs. *Read:* the texts. Costs, T1, RR-1, P3, RP-031 and statements about code are taken from the papers, not from the source.

## Too strong, most harmful first

| Reason | The map says | The papers say | Right by the record | Pairs |
|---|---|---|---|---|
| C13-R1 | Node: "5/5 testable pitch metrics behaved as predicted", "checked only in X6". `C13.json`: "a partial check". Nothing after X6 | E59: the composite scored chord and arpeggio patterns above all 24 songs and leaves quality wording. E41: 8 of 825 checked relations violated. E64: 39 metrics marked invalid until fixed, four of the five X6 metrics among them. The reason is narrowed to metrics whose declared relations hold | Papers (E41, E59, E64: contrary) | 1, 2, 3, 4 |
| C04-R3 | Node: "No X1-X7 run uses an LLM". `C04.json`: sound checks "in MidiGenesis are deterministic analyzers and lint". No E47 | E47 backs only that the critic names a planted place more often than a random pick: 163 of 283 were named before the fault, 161 of the 213 hits also with the fault removed (ruling 258) | Papers (E47) | 5, 6, 7, 8 |
| C15-R2 | Node: counts carry a detection error, "exact forms". `C15.json`: "None detects ... or reports a detection error" | E04: recall 670 of 670, but 102 of 166 unrelated and 146 of 168 engine-made songs flagged; at the shipped threshold a hit does not tell a planted theme from chance | Papers (E04) | 9, 10, 11, 13 |
| C10-R2 | `C10.json`: the withheld categories "hold for prompt and turn text". Node: since 6a3fe843 track names are aliased | AI Regenerate, Vary and Revise sent real track names and notes with name sharing off, at the pin and in the RC1 build, and still send the names (technical report 3.3 and Table T2) | Papers (code reading reported there; I did not read the code) | 14, 15 |
| C12-R1 | Node and `C12.json`: reservation and caps bound the spend; no word on the studio. The map row has it | At the pin only the validation tool saved reservations; the studio saved none and set no money cap on a song request (manuscript 3.4 and Table of parts) | Papers and the map row | 16, 17 |
| C02-R1 | Node: E02 shift 0.5 and "14 of 24", no side effect | E02 also moved note density beyond the registered margin, so it backs only "full plans score above flat plans on form" (ruling 259) | Papers (E02) | 8, 18, 19, 20 |
| C01-R2 | No E49 in the node or `C01.json` | E49: the parser rejected 4 sentences the machine-readable grammar allows; the reason is narrowed until fixed and measured again | Papers (E49: contrary) | 21, 22 |
| C20-R2 | No E41 | Limited to metrics and engines whose declared relations hold | Papers (E41) | 23, 24 |
| C05-R3 | No E50 | E50: 3 of 83 error codes, mechanical repairer only; the registered falsifier is met too | Papers (E50) | 25, 26 |
| C09-R1 | E08 "lost no accepted revision in 595 killed processes" | Same count, but 203 kills probably came before the write and 163 after it was stored; autosave and promotion not tested | Papers (E08) | 27, 28 |
| C07-R2 | `C07.json`: the same 595 without that limit | As above | Papers (E08) | 29 |
| C16-R1 | No word that the registered outcome is null | E03: `null`, 60 swing dead zones, "claim limited" | Papers (E03) | 32, 33 |
| C18-R4 | Node: E32 "keeps its route" | E32 not run; on a corrected build recall 0.496 [0.282, 0.710] against 0.8, not met | Papers (E32) | 34, 35 |
| C17-R2 | Node: "motif_recurrence 24/24 (construct check)" | E64 marks that metric invalid until fixed | Papers (E64) | 36 |

## Behind

| Reason | The map says | The papers say | Right by the record | Pairs |
|---|---|---|---|---|
| C17-R4 | `C17.json`: TENSION "read by no generator", "tension as a control is untested" | The RC1 build realises TENSION (manuscript 3.1); E03 measured it at 0.993 | Papers for RC1; the map for the pin. **Technical report Table T2 is wrong** (below) | 37, 38, 39, 40, 41 |
| C08-R1 | `C08.json`: "no MidiGenesis export was read back by a named tool or opened in a DAW". The claim in the same file names the REAPER import | 41 MIDI files imported into REAPER on 2026-12-01 | Papers; the file contradicts itself | 48, 50 |
| C08-R2 | Node: "no MIDI or MusicXML roundtrip ran" | E07: 68,580 of 68,580 notes with the project's own reader; MusicXML not measured | Papers (E07) | 47, 49 |
| C08-R4 | `C08.json`: "only MGL roundtrips are measured" | E07 is a MIDI roundtrip; no difference arose, so listing one was not tested | Papers (E07) | 51 |
| C07-R3 | `C07.json`: the false-refusal rate "is unmeasured", "untested" | E06: 0 of 300 allowed edits beside a region lock refused; one narrow case | Papers (E06) | 44, 45, 46 |
| C07-R1 | Node: "over-refusal is unmeasured". `C07.json` has E60 | E60: 40 of 40 stale but non-conflicting edits refused, by design | Papers (E60) | 44 |
| C16-R3 | Map row and node: velocity through MGL "untested" | E03 set it on drum tracks: 0.996 | Papers (E03) | 30, 31, 32 |
| C03-R2 | Node: X3 only, "`energy` weak" | E03 on the later build: density, energy, velocity, TENSION at 0.993 or more | Both; the builds differ | 42 |
| C05-R1 | Node: P1a only | T1 +0.317, RR-1 +0.300, P3 +0.333 more accepted plans with the checker as a tool, about three times the cost, no gain seen at equal cost | Papers (manuscript 6.4; I did not recompute) | 25 |
| C05-R2 | No E05 | 0 of 600 invalid plans passed; 12 named kinds of edit | Papers (E05) | 25 |
| C06-R1 | Node: "no X run tests revision" | E29 not estimable; post hoc 38 of 101 repaired against 59 of 300 fresh | Papers | 43 |
| C13-R3 | No E10 | E10: null and without information (3 of 24 songs differ) | Papers (E10) | 3 |
| C13-R4 | No E09, E64 | E09: ICC 0.996 between briefs | Papers (E09) | 3 |
| C14-R2 | X7 only | E11: first picks differ in 24 of 48 pools; the pass value cannot differ by construction | Papers (E11) | 52 |
| C15-R3 | Node: "No experiment varies a plan" | E02 removes sections and themes | Papers (E02) | 12 |
| C17-R3 | No E17 | E17: the same score on all 24 songs; benefit at section ends unmeasured | Papers (E17) | 38 |
| C20-R1 | `C20.json`: X1 tested "not recorded LLM plans"; a census in CI is only "proposed". Map: one machine, one build | X8 did test 183; a test pins the X1 census on a later build; the Linux repeat on the same computer gave the same 1,670 songs; E01 150 of 150 | Papers | 24, 53, 54, 56 |

Claims, not reasons: **C04** leaves out that arm C's planning step did not show higher adherence than arm D (RP-031;
pair 6). **The map's** opening names X1 to X8 only, and its list of experiments against the thesis leaves out E41, E49,
E59, E64, E02 and E47 (pairs 55, 60).

## The same

Registered entry not named: C01-R1 (E42, E65); C01-R3 (E42); C02-R3 (E17); C02-R4 (E50, E59, E65); C03-R1 (E41 (7 engine components fail the transposition relation)); C03-R3 (E42); C03-R4 (E01, E49); C04-R4 (E06); C06-R4 (E34, E36, E47, E48); C09-R2 (E08); C10-R3 (E34 (mock)); C12-R2 (E36 (mock)); C13-R2 (E39, E59); C14-R1 (E11); C14-R3 (E04); C14-R4 (E11, E39); C15-R4 (E02, E41); C17-R1 (E02); C18-R2 (E04); C19-R2 (E04); C20-R3 (E01, E39, E41, E49); C20-R4 (E02).

The same: C01-R4, C02-R2, C04-R1, C04-R2, C05-R4, C06-R2, C06-R3, C07-R4, C08-R3, C09-R3, C09-R4, C10-R1, C10-R4, C11-R1, C11-R2, C11-R3, C11-R4, C12-R3, C12-R4, C15-R1, C16-R2, C16-R4, C18-R1, C18-R3, C19-R1, C19-R3, C19-R4.

E13, E14, E15, E26, E29, E31, E35, E44, E46, E51, E52 and E56 to E58 gave no result; a map that leaves them out claims nothing false.

## A paper is wrong

**Technical report Table T2, row "14: TENSION and CADENCE":** "None: no result uses TENSION or CADENCE as a realised control".
E03 varied TENSION on the RC1 build, which realises it (median rank correlation 0.993 [0.990, 0.997]). The table is about X1 to X8, so this
is a scope slip, not a wrong number. Pair 61.

**Not in any paper:** E03 also registered an interaction. TENSION times ENERGY on mean note velocity is 1.62 [1.41, 1.93] over 24
songs (`secondary.interaction`, ran). It bears on C17-R4 (separate targets) and C03-R2 (parameters interact). A search of both papers for it
found nothing. Whether to report it is the lead's decision; no pair is offered.

**One rule of the outline is out of date:** its header, written by `tools/integrate.py`, says "Repository experiments never appear
here". They do (X1 to X8, E07, E08, E60). Proposal: "Repository experiments appear only as remarks and never count as links". No pair, because tools are not edited here.

## Check of the method

- **Known answer:** C04-R3 had to come out as "too strong". It did.
- **C10-R2, first called "the same": I was wrong.** The file states a gap at the pin openly (tool results), so it looked complete. A
  search of the papers for "name sharing" found a second gap, in three commands, that the map does not have. It moved to "too strong".
- **C19-R2, called "the same": it held.** E04's originality screen scored 670 of 670, which could overturn "at an unmeasured error rate".
  It does not: the screen compared each song with its own source, so the score is true by construction.
- Because one of two failed, two more were tried. **C12-R1** (open until then) moved to "too strong". **C08-R4** moved from "the same" to "behind".
- So the method misses gaps that are stated only in a paper's system chapter and not in a result table. The 49 "same" verdicts were not all
  attacked in this way. More of them may be wrong.

## What the generated files would say

`tools/integrate.py` was run on two scratch copies, without and with the pairs. The first gives today's files exactly. With the pairs, 21 lines of
`assertionoutline.md` change and 1 line of `counterarguments.md` (C20); `bibliography.bib`, the matrix and the validation report do not change. Each
changed line is the new text of its `C##.json` field, under the headings below:

- claim line: C09, C16, C17;
- reason line: C01-R2, C02-R1, C04-R3, C05-R3, C07-R2, C07-R3, C08-R1, C08-R4, C10-R2, C12-R1, C13-R1, C17-R4, C20-R1, C20-R2;
- argument line: C07-R3, C15-R2, C17-R4;
- counterargument line: C20.

## Pairs

61 pairs in 35 files. Tested on scratch copies made from origin/research/paper: each old text occurs once, line counts stay equal, all
`C##.json` still parse, and `check_tables.py` gives 0 problems in 59 files. Some old texts are long, or end with a quotation mark: the
same words also stand in the file's `wording_log`, and only the longer text is unique.

- Each changed `C##.json` also needs a `wording_log` line. That adds a line, so it cannot be a pair.
- The nodes had a limit of 275 words; 17 of the 20 are above or at it today. The pairs add more: C01 283 to 308; C02 292 to 325; C03 279 to 307; C04 262 to 324; C05 316 to 372; C06 269 to 297; C07 315 to 340; C08 297 to 340; C09 299 to 316; C10 302 to 315; C12 335 to 352; C13 280 to 352; C14 284 to 304; C15 274 to 317; C16 275 to 311; C17 289 to 332; C18 357 to 384; C20 307 to 339. If the limit still counts, the lead must choose what to cut.
- `integrate.py` must be run once after the `C##.json` pairs.

**1. argument-map, `argument-map.md`**

```text
OLD: | C13 | RP-130 | Symbolic metrics are diagnostics, not universal quality measures |
NEW: | C13 | RP-130 | Symbolic metrics are diagnostics, not universal quality measures. After RC1 this holds only for metrics whose declared relations hold (E41, E64), and the composite score is not used in quality wording (E59) |
```

**2. C13, `argument-nodes/C13.md`**

```text
OLD: Construct capture checked only in X6;
NEW: Construct capture checked only in X6 (RC1 E64 later marked four of its five metrics invalid until fixed);
```

**3. C13, `argument-nodes/C13.md`**

```text
OLD: the composite matched a random ranking (0.68 vs 0.70). X1-X5: none.
NEW: the composite matched a random ranking (0.68 vs 0.70). X1-X5: none. RC1 (against, exploratory): E59 scored chord and arpeggio patterns above all 24 songs; E41 found 8 of 825 checked relations violated; in E64 39 metrics moved under a control. R1 is narrowed to metrics whose declared relations hold. E09: the composite varies with the brief (ICC 0.996), hardly with the seed. E10 gave no information (3 of 24 songs differed).
```

**4. C13, `evidence/literature/C13.json`**

```text
OLD: link). Whether a given metric captures its construct must be checked per metric: X6 ran only a sensitivity screen on five pitch metrics (one full shuffle and a fixed 0.05 tolerance, not an equivalence test), a partial check.
NEW: link). Whether a given metric captures its construct must be checked per metric: X6 ran only a sensitivity screen on five pitch metrics (one full shuffle and a fixed 0.05 tolerance, not an equivalence test), a partial check. RC1 (exploratory) narrows this reason to metrics whose declared relations hold: 8 of 825 checked relations were violated (E41), 39 metrics moved under a control that should not move them, four of the five X6 metrics among them (E64), and the composite scored chord and arpeggio patterns above all 24 songs (E59).
```

**5. argument-map, `argument-map.md`**

```text
OLD: Separate agents gained only under some conditions |
NEW: Separate agents gained only under some conditions. Our own rule-based critic names planted places more often than a random pick, but it named most of them without the fault too, so this does not show that it finds faults (E47) |
```

**6. C04, `argument-nodes/C04.md`**

```text
OLD: No X1-X7 run uses an LLM (RQ04 blocked).
NEW: No X1-X7 run uses an LLM (RQ04 blocked). RC1 E47 (R3, narrowed): our critic names a planted place more often than a random pick, but it named 163 of the 283 places before the fault, and 161 of its 213 hits with the fault removed. RP-031: the planning step of the route with several roles did not show higher adherence than the best-ranked of ten plans; roles themselves stay untested.
```

**7. C04, `evidence/literature/C04.json`**

```text
OLD: detect real errors at low recall and favour their own outputs.
NEW: detect real errors at low recall and favour their own outputs. The rule-based critic of MidiGenesis names a planted place more often than a random pick, but it named 161 of its 213 hits with the fault removed too, so this does not show that it finds faults (RC1 entry E47, exploratory).
```

**8. README, `README.md`**

```text
OLD: equal to the threshold of 6, with no margin. Exploratory. | rulings §188, §193 |
NEW: equal to the threshold of 6, with no margin. Exploratory. Two of the six are narrowed since 2026-12-23: C04-R3 (E47) and C02-R1 (E02). | rulings §188, §193, §258, §259 |
```

**9. argument-map, `argument-map.md`**

```text
OLD: These measures are guards, not quality scores |
NEW: These measures are guards, not quality scores. At its shipped threshold, a hit of the motif finder does not tell a planted theme from chance (E04) |
```

**10. C15, `argument-nodes/C15.md`**

```text
OLD: carry detection error (MidiGenesis: exact forms);
NEW: carry detection error (MidiGenesis: exact forms; the RC1 motif finder found 670 of 670 planted copies but also flagged 102 of 166 unrelated and 146 of 168 engine-made songs, E04);
```

**11. C15, `argument-nodes/C15.md`**

```text
OLD: phrase development in 19/24;
NEW: phrase development in 19/24 (E64 later marked the last two metrics invalid until fixed);
```

**12. C15, `argument-nodes/C15.md`**

```text
OLD: No experiment varies a plan;
NEW: None of X1-X8 varies a plan (RC1 E02 removes sections or themes, see C02);
```

**13. C15, `evidence/literature/C15.json`**

```text
OLD: None detects varied or ornamented occurrences or reports a detection error. R
NEW: At the pin none detects varied or ornamented occurrences or reports a detection error. On the RC1 build a motif finder found 670 of 670 planted copies (0.997 [0.990, 1.0] with 2 refused plantings as misses) but also flagged 102 of 166 unrelated songs (0.61 [0.52, 0.71]) and 146 of 168 engine-made ones (0.87 [0.77, 0.95]), so at its shipped threshold a hit does not tell a planted recurrence from chance (E04, exploratory). R
```

**14. C10, `argument-nodes/C10.md`**

```text
OLD: redacts, caps, aliases track names)
NEW: redacts, caps, aliases track names; AI Regenerate, Vary and Revise still send real names with name sharing off)
```

**15. C10, `evidence/literature/C10.json`**

```text
OLD: the notes and track names song.notes returns, were sent unredacted."
NEW: the notes and track names song.notes returns, were sent unredacted. At the pin and in the RC1 build, AI Regenerate, Vary and Revise also sent the real names and notes of the chosen tracks with name sharing off."
```

**16. C12, `argument-nodes/C12.md`**

```text
OLD: default caps, cap-hit rate unmeasured.
NEW: default caps, cap-hit rate unmeasured; at the pin the studio saves no reservation and sets no money cap on a song request.
```

**17. C12, `evidence/literature/C12.json`**

```text
OLD: so the cap must be set per model and task and the truncation rate reported."
NEW: so the cap must be set per model and task and the truncation rate reported. At the pin only the validation tool saved reservations; the studio saved none and set no money cap on a song request."
```

**18. C02, `argument-nodes/C02.md`**

```text
OLD: The flat arm can only score 0; 14 of 24 full plans score above it.
NEW: The flat arm can only score 0; 14 of 24 full plans score above it. Removing the sections also changed note density beyond the registered margin, so E02 backs R1 only as "full plans score above flat plans on form".
```

**19. C02, `argument-nodes/C02.md`**

```text
OLD:   19/24. X1: 60/60 identical compiles.
NEW:   19/24 (E64 later marked both metrics invalid until fixed). X1: 60/60 identical compiles.
```

**20. C02, `evidence/literature/C02.json`**

```text
OLD: are not perceptually validated, and no study tests an LLM-written form plan."
NEW: are not perceptually validated, and no study tests an LLM-written form plan. RC1 entry E02 (exploratory) shows only that full plans score above flat plans on form: the flat plan can only score 0, and removing the sections also changed note density beyond the registered margin."
```

**21. C01, `argument-nodes/C01.md`**

```text
OLD: direct-notes arm; 79 carry unrealised constructs.
NEW: direct-notes arm; 79 carry unrealised constructs. RC1 E49 (against, R2): the parser rejected 4 sentences that our machine-readable grammar allows, so R2 is narrowed until this is fixed and measured again.
```

**22. C01, `evidence/literature/C01.json`**

```text
OLD: accepted plans. Rule-valid output can still be musically degenerate, and strict formats can cost content quality."
NEW: accepted plans. In RC1 entry E49 the parser rejected 4 sentences that the project's machine-readable grammar allows, so this reason is narrowed until that is fixed and measured again. Rule-valid output can still be musically degenerate, and strict formats can cost content quality."
```

**23. C20, `evidence/literature/C20.json`**

```text
OLD: (data, prompts, metrics) and may not transfer to other interfaces.
NEW: (data, prompts, metrics) and may not transfer to other interfaces. For MidiGenesis this is limited to metrics and engines whose declared relations hold (RC1 entry E41: 8 of 825 checked relations violated, and 7 engine components fail the transposition relation).
```

**24. C20, `argument-nodes/C20.md`**

```text
OLD: byte-identical on rerun and to earlier-build hashes.
NEW: byte-identical on rerun and to earlier-build hashes. RC1 E01: 150/150 cases identical between two build configurations. A Linux repeat on the same computer gave the same 1,670 songs. E41 limits R2 to metrics and engines whose declared relations hold.
```

**25. C05, `argument-nodes/C05.md`**

```text
OLD: P1a (exploratory): Claude 31, 36 tool calls, Qwen 0.
NEW: P1a (exploratory): Claude 31, 36 tool calls, Qwen 0. RC1: E05 passed 0 of 600 invalid plans (12 named kinds of edit); E50 (R3, narrow): a "did you mean" hint repaired 3 of 83 error codes for a mechanical repairer. Later trials with the checker as a tool: more accepted plans at about three times the cost per attempt; no gain seen at equal cost.
```

**26. C05, `evidence/literature/C05.json`**

```text
OLD: do not estimate the product's acceptance."
NEW: do not estimate the product's acceptance. RC1 entry E50 (exploratory, narrow): for a mechanical repairer, a hint that names the nearest valid name repaired 3 of 83 error codes; this is not evidence that hints help in general."
```

**27. C09, `argument-nodes/C09.md`**

```text
OLD: lost no accepted revision in 595 killed processes, no power cut.
NEW: lost no accepted revision in 595 killed processes (203 probably hit before the write, 163 after the version was stored; autosave and promotion not tested), no power cut.
```

**28. C09, `evidence/literature/C09.json`**

```text
OLD: lost no accepted revision in 595 killed processes; no power cut
NEW: lost no accepted revision in 595 killed processes, of which 203 probably hit before the write and 163 after the version was stored; no autosave or promotion under a kill, no power cut
```

**29. C07, `evidence/literature/C07.json`**

```text
OLD: (595 of 1,000 histories, no accepted version lost)
NEW: (595 of 1,000 histories, no accepted version lost; 203 of the kills probably came before the write and 163 after the version was stored)
```

**30. argument-map, `argument-map.md`**

```text
OLD: measurable (velocity through MGL is untested)
NEW: measurable. RC1 E03 (later build) set velocity through MGL on drum tracks only; its registered outcome is null, because some swing settings had no effect
```

**31. C16, `argument-nodes/C16.md`**

```text
OLD: (velocity via MGL, untested)
NEW: (velocity via MGL, tested on drum tracks only)
```

**32. C16, `argument-nodes/C16.md`**

```text
OLD: no velocity control (ρ ≥ 0.8 in 0/6).
NEW: no velocity control (ρ ≥ 0.8 in 0/6). RC1 E03, later build: all five parameters followed their settings (median ρ 0.993 or more), but the registered outcome is null: swing had 60 dead zones, all in the two 6/8 songs.
```

**33. C16, `evidence/literature/C16.json`**

```text
OLD: (E07; X5's 2,505 same-pitch overlaps are engine output resolved at SMF v2 export, not a measured loss). For a deterministic engine, settable means only that
NEW: (E07; X5's 2,505 same-pitch overlaps are engine output resolved at SMF v2 export, not a measured loss). RC1 entry E03 (exploratory) has the registered outcome null: the measured values followed the settings of all five parameters tried, but swing had 60 dead zones, all in two songs in 6/8. For a deterministic engine, settable means only that
```

**34. C18, `argument-nodes/C18.md`**

```text
OLD: RC1 E32 as its route (rulings §53);
NEW: RC1 E32 as its route (rulings §53): not run on the frozen build; on a corrected build, recall was 0.496 [0.282, 0.710] against the registered 0.8, not met;
```

**35. C18, `argument-nodes/C18.md`**

```text
OLD: fell after pitch shuffles in 24/24.
NEW: fell after pitch shuffles in 24/24 (metric marked invalid until fixed, E64).
```

**36. C17, `argument-nodes/C17.md`**

```text
OLD: (construct check). X1
NEW: (construct check; metric marked invalid until fixed, E64). X1
```

**37. C17, `argument-nodes/C17.md`**

```text
OLD: (no engine realises our TENSION)
NEW: (no engine realised our TENSION at the pin; the RC1 build does)
```

**38. C17, `argument-nodes/C17.md`**

```text
OLD: X4, X5, X7 not bearing.
NEW: X4, X5, X7 not bearing. RC1 E03: measured tension followed the TENSION setting (median rho 0.993), but TENSION and ENERGY do not act apart on loudness. E17: the boundary-aware engine scored the same on all 24 songs, so a benefit at section ends is unmeasured.
```

**39. C17, `evidence/literature/C17.json`**

```text
OLD: "Explicit section plans state schematic full-song targets (section sequence, recurrence within bounds, boundary conventions, per-section length) that can be checked outside the generator, and arrangement targets that the pinned compiler realises: tracks per section (MUTE, per-section IN) and per-section DENSITY change notes, and a section's ENERGY value is passed to engines. Only ENERGY ramp ends are recorded without effect, and section TENSION is stored and measured but read by no generator. The
NEW: "Explicit section plans state schematic full-song targets (section sequence, recurrence within bounds, boundary conventions, per-section length) that can be checked outside the generator, and arrangement targets that the pinned compiler realises: tracks per section (MUTE, per-section IN) and per-section DENSITY change notes, and a section's ENERGY value is passed to engines. Only ENERGY ramp ends are recorded without effect, and section TENSION was stored and measured but read by no generator (the later RC1 build realises it: in E03 measured tension followed the setting, median rank correlation 0.993). The
```

**40. C17, `evidence/literature/C17.json`**

```text
OLD: the section TENSION field is stored and measured but read by no generator, so it is a measured target, not a control). 
NEW: the section TENSION field was read by no generator at the pin, so there it was a measured target, not a control; the RC1 build realises it, and in E03 measured tension followed the setting). 
```

**41. C17, `evidence/literature/C17.json`**

```text
OLD: so tension as a control is untested."
NEW: so tension as a control was untested at that commit; RC1 entry E03 later tested it on a build that realises it (median rank correlation 0.993, exploratory)."
```

**42. C03, `argument-nodes/C03.md`**

```text
OLD: `energy` weak, thresholded.
NEW: `energy` weak, thresholded. RC1 E03, later build (exploratory): density, energy, velocity and TENSION followed their settings (median rho 0.993 or more); registered outcome null, because some swing settings had no effect. TENSION and ENERGY do not act apart on loudness (E03's registered interaction).
```

**43. C06, `argument-nodes/C06.md`**

```text
OLD: no X run tests revision;
NEW: no X run tests revision; RC1 E29 (repair against best-of-N) gave no estimate; post hoc, one repair call succeeded for 38 of 101 refused plans, a fresh plan in 59 of 300 cells;
```

**44. C07, `argument-nodes/C07.md`**

```text
OLD: over-refusal is unmeasured;
NEW: over-refusal in real use is unmeasured (constructed cases: E60 refused 40 of 40 stale but non-conflicting edits, E06 refused 0 of 300 allowed edits beside a region lock);
```

**45. C07, `evidence/literature/C07.json`**

```text
OLD: "Because locks enforced by the workspace at commit time refuse any proposal from an agent actor (in-app roles and MCP) that changes a locked unit as the check defines it, whether or not the model honours them, locked material stays as accepted at that grain (for a locked section the commit compares the section record, not the notes in its bars; those notes are protected only by MGL region operations, which refuse edits overlapping a locked section, or by a region lock, so an envelope-level proposal that changes them is accepted). Only the person may change locks, and the person is identified by host, not authenticated: the command line and GUI always act as the person, so a script or model driving the command line can clear a lock and change the unit in one lock_change commit recorded as the person's (a fix is planned after the pin). The grain of the lock (section, track, bar region, note or chord) sets how many valid proposals are also refused, that false-refusal rate is unmeasured
NEW: "Because locks enforced by the workspace at commit time refuse any proposal from an agent actor (in-app roles and MCP) that changes a locked unit as the check defines it, whether or not the model honours them, locked material stays as accepted at that grain (for a locked section the commit compares the section record, not the notes in its bars; those notes are protected only by MGL region operations, which refuse edits overlapping a locked section, or by a region lock, so an envelope-level proposal that changes them is accepted). Only the person may change locks, and the person is identified by host, not authenticated: the command line and GUI always act as the person, so a script or model driving the command line can clear a lock and change the unit in one lock_change commit recorded as the person's (a fix is planned after the pin). The grain of the lock (section, track, bar region, note or chord) sets how many valid proposals are also refused, that false-refusal rate is unmeasured in real use (RC1 entry E06: 0 of 300 allowed one-note edits beside a region lock were refused)
```

**46. C07, `evidence/literature/C07.json`**

```text
OLD: false refusals under MidiGenesis locks are untested,
NEW: false refusals under MidiGenesis locks were tested in one narrow case only (E06: 0 of 300),
```

**47. C08, `argument-nodes/C08.md`**

```text
OLD: no MIDI or MusicXML roundtrip ran.
NEW: no MusicXML roundtrip ran, and the MIDI roundtrip of RC1 E07 used our own reader.
```

**48. C08, `argument-nodes/C08.md`**

```text
OLD: for MidiGenesis exports, a proposal, not a result.
NEW: other tools have read our exports in one import test only (41 MIDI files, REAPER).
```

**49. C08, `argument-nodes/C08.md`**

```text
OLD: roundtrip identical; 8 same-pitch overlaps dropped, none added.
NEW: roundtrip identical; 8 same-pitch overlaps dropped, none added. E07 (RC1, for, limit): 68,580 of 68,580 notes kept when exported MIDI files were read and exported again; no difference arose, so listing one was not tested.
```

**50. C08, `evidence/literature/C08.json`**

```text
OLD: "Because standard MIDI note, timing and tempo events are a pervasive interchange layer read by common toolkits (MusPy, Partitura) and written by at least one (MusPy); beyond that layer what survives depends on the writer and the reader: key events are often omitted or a default C major, meter rests on a 4/4 default and a first-tick convention, track and instrument names are not standardized, notation-program exports can carry malformed events (implausible time signatures, zero-length notes), and converters render the same MIDI into different notation, so cross-tool inspection must name its tools. This is format-level support only: no MidiGenesis export was read back by a named tool or opened in a DAW or notation editor in this paper.
NEW: "Because standard MIDI note, timing and tempo events are a pervasive interchange layer read by common toolkits (MusPy, Partitura) and written by at least one (MusPy); beyond that layer what survives depends on the writer and the reader: key events are often omitted or a default C major, meter rests on a 4/4 default and a first-tick convention, track and instrument names are not standardized, notation-program exports can carry malformed events (implausible time signatures, zero-length notes), and converters render the same MIDI into different notation, so cross-tool inspection must name its tools. This is format-level support only: one automated import of 41 exported MIDI files into REAPER (2026-12-01) is the only reading of MidiGenesis exports by another tool in this paper.
```

**51. C08, `evidence/literature/C08.json`**

```text
OLD: "Because canonical music-aware forms (bar trees, canonicalised MusicXML, onset-matched note events) give a comparison tool fixed units to match, so differences between two score files can be listed and counted for that tool and metric; the counts are not tool-independent (two diff tools differed 2.1-4.4x on six of seven pairs and agreed on one; OMR-NED was 1.1-2.3 times SER, and in the quartet texture the kern-ekern gap was 1 point under one metric and 43 under the other; MUSTER sub-scores lead to different conclusions), agree only moderately with human-judged severity, and need well-formed input. The evidence comes from optical music recognition, score-diff and one-way format-translation work, not generator roundtrips; in this paper only MGL roundtrips are measured (X5; X8 on 183 recorded LLM plans), with one comparison (canonical note events), and they test
NEW: "Because canonical music-aware forms (bar trees, canonicalised MusicXML, onset-matched note events) give a comparison tool fixed units to match, so differences between two score files can be listed and counted for that tool and metric; the counts are not tool-independent (two diff tools differed 2.1-4.4x on six of seven pairs and agreed on one; OMR-NED was 1.1-2.3 times SER, and in the quartet texture the kern-ekern gap was 1 point under one metric and 43 under the other; MUSTER sub-scores lead to different conclusions), agree only moderately with human-judged severity, and need well-formed input. The evidence comes from optical music recognition, score-diff and one-way format-translation work, not generator roundtrips; in this paper one MIDI roundtrip was measured with the project's own reader (E07: no difference arose) and MGL roundtrips (X5; X8 on 183 recorded LLM plans) with one comparison (canonical note events); the MGL roundtrips test
```

**52. C14, `argument-nodes/C14.md`**

```text
OLD: No gain; R3, R4 untested.
NEW: No gain; R3, R4 untested. RC1 E11: four rankers chose different first picks in 24 of 48 pools, 13 of them through ties broken by name; their pass value cannot differ, by construction.
```

**53. C20, `evidence/literature/C20.json`**

```text
OLD: with the runtime library varied, is a proposed experiment, not a result."
NEW: with the runtime library varied, is a proposed experiment, not a result (since then a test pins the X1 census on a later build, and a repeat on Linux on the same computer gave the same 1,670 songs)."
```

**54. C20, `evidence/literature/C20.json`**

```text
OLD: fixtures and briefs, not recorded LLM plans); no cross-machine test exists
NEW: fixtures and briefs; X8 adds 183 recorded LLM plans); no cross-machine test exists
```

**55. argument-map, `argument-map.md`**

```text
OLD: own experiments (X1-X7, and X8 on recorded LLM plans). Nothing
NEW: own experiments (X1-X7, X8 on recorded LLM plans, and the exploratory RC1 entries, E and two digits, of manuscript Section 6). Nothing
```

**56. argument-map, `argument-map.md`**

```text
OLD:   reproducible. No cross-machine test exists.
NEW:   reproducible. A repeat on Linux on the same computer gave the same 1,670 songs; no cross-machine test exists.
```

**57. argument-map, `argument-map.md`**

```text
OLD: - **C04-R4:** blocked, with no study.
NEW: - **C04-R4:** three counted studies, none about music.
```

**58. argument-map, `argument-map.md`**

```text
OLD: 36 reasons have only 2 verified links, and C04-R4 has none.
NEW: C14-R1 has only 2 verified links, and 13 reasons have 3 (matrix, read 2026-12-23).
```

**59. argument-map, `argument-map.md`**

```text
OLD: 35 reasons have no direct link. Their
NEW: 8 reasons have no direct link (C03-R4, C07-R3, C09-R1, C09-R4, C12-R2, C12-R3, C18-R3, C19-R1). Their
```

**60. argument-map, `argument-map.md`**

```text
OLD: and the parameter mapping in X3. These are
NEW: and the parameter mapping in X3. In RC1, E41, E49, E59 and E64 did not meet their criterion, and E02 and E47 met theirs but narrow C02-R1 and C04-R3. These are
```

**61. technical-report, `technical-report.md`**

```text
OLD: None: no result uses TENSION or CADENCE as a realised control
NEW: None for X1-X8. RC1 entry E03 later varied TENSION on the RC1 build (median rank correlation 0.993); no result uses CADENCE as a realised control
```

## What was not read or run

- E43 and E63 are not run (`holdout_sealed`); nothing about them was opened.
- Request logs, prompts and replies were not opened.
- The 392 counted links were counted, not compared one by one with the papers. Some argument texts and counterarguments were read in part.
- Code was not read for the statements on C10-R2 and C12-R1; they rest on the papers' own code readings. That the 17 songs with their own drums had velocity set through MGL is
  inferred from the entry's code.
- `trace.md`, `experiments.md` and the per-claim review files were not compared.
- Two folder listings were made without a name filter first. No closed name appeared and nothing closed was opened.

## Second reading by the research lead (2026-12-23, 07:56 EST)

- **Applied:** all 61 pairs, each changed `C##.json` with its own `wording_log` line, then `integrate.py`. Run on the unchanged tree first, it changed no file.
- **Checked by me:** every number with a decimal, a thousands comma or "x of y" that a pair adds stands in the papers. Two did not in that form: "8 of 825" (E41: 817 held, 8
  violated, 73 not checked) and "24 of 48" (E11). Both agree with the record. I did not repeat the 80 verdicts, and I read no code for C10-R2 and C12-R1.
- **Changed by me:** pair 52 now says that 13 of the 24 different first picks came from ties broken by name. Pairs 38 and 42 name the interaction below.
- **The unreported interaction of E03 is now reported** in both papers. It is a registered secondary result, so leaving it out was an omission, whatever it says. By the code
  (`tools/evidence/entries/e03.cpp:459`) 1.62 is a quarter of a difference of differences: from TENSION 0 to 1, mean note velocity changes by about 6.5 steps more at ENERGY 1
  than at ENERGY 0 (4 x 1.62; interval 5.6 to 7.7). So the two settings do not act apart on loudness. It is the product's own output, not a listening result.
- **Word limit:** the 275 words for a node are given up. Most nodes were over it before, and cutting limits to save words would be the wrong saving.
