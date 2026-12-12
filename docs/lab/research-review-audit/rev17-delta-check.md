# REV-17 delta check: manuscript text changed on 2026-12-09

Research audit, 2026-12-09 (EST). A REV-17-style source and number check of the text that changed tonight, done
before the full REV-17 rerun. Input: `git diff 1cb810f3d HEAD -- docs/lab/paper/manuscript.md` on `research/paper`
(185 lines added, 29 removed). The changes are REV-06 E01-E22, REV-04 R01-R11 and lead edits L01-L02, as listed in
[rev06-manuscript-edits.md](rev06-manuscript-edits.md).

Rules kept: `manuscript.md` and every registered or frozen file were read only. Nothing was built, run or committed.
out/ and the holdout were not searched or opened. Line numbers are for `manuscript.md` at HEAD.

## Method

For every added or changed sentence (table rows counted as sentences):
1. Each number against its named committed source.
2. Each citation key or named work against `docs/lab/paper/sources.csv`.
3. Each "not answered", "exploratory" or "claims not made" statement against the registered texts
   (`researchquestions.md`, `round6/experiments-r6.md`, `paper/v2/paid-supplement-draft.md`,
   `paper/v2/rp031-protocol.md`, `deviations.md`) and the owner rulings in
   [rev18-reconciliation.md](rev18-reconciliation.md) (G1, G3).
4. Consistency with deviations.md items 23-35. Items 23-31 are identical on this branch and on main (compared with
   line endings ignored). Items 32-35 exist only on main (`git show main:docs/lab/paper/deviations.md`).
5. No RC1 outcome stated or predicted.
6. No banned word from [rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) section 2.1.

Verdicts follow REV-17: **correct**, or **fix needed** with the problem type in the style of the `problem` column
of [rev17-findings.csv](rev17-findings.csv) (for example "Overstated", "Wrong", "Stale").

## Summary

- Sentences checked: **170** (including the 6 rows of Table 5a, the 9 disclosure rows and the 20 claims-not-made
  items).
- Verdicts: **159 correct, 11 fix needed** (6 substantive, 5 minor).
- Citations: the changed text adds **no** citation key and names no new work. The one quotation is from
  `researchquestions.md` line 3 and is verbatim (its last sentence is left out, as REV-06 E04 states). No
  `sources.csv` lookup was needed. Literature citations in surrounding unchanged text (Dacrema et al. 2019; Melis et
  al. 2018) were not touched by the edits.
- No RC1 outcome is stated or predicted. Two places use a past tense about the runs' build or arms (fixes 3, 7, 8);
  the fixes make them plans or point to the slots.
- Banned words: every hit in the added text is negated, quoted or in the claims-not-made list ("never as
  confirmation", "neither confirm nor correct", "recorded, not reproducible", "better music", "first", item 18's
  "confirmatory"), or is the ordinal "the first wave". "Holm-significant" (E10) is qualified "in that study's own
  analysis; read here as exploratory", which meets the 2.1 rule in substance.

## Fixes needed

| # | Anchor phrase (line) | Check | Verdict | Fix (old -> new) |
|---|---|---|---|---|
| 1 | "no arm compared plans with direct note writing, roles with one" (20, abstract, E02) | Claim vs registered texts | **Fix needed: contradicts registered text (Overstated).** The paid supplement, part of RC1, registers arm D as a matched-budget arm: "k one-shot plans ... so that D's median USD per brief is about C's" (`v2/paid-supplement-draft.md:25`), and "C vs D (matched budget)" (:31). Arm C is the product's role route (`aisong`, coordinator with role tools, :24). Item 34 runs "A+B and D as registered". So a matched-budget contrast of roles against one-shot plans is registered and is running. The statement holds only for the 42 Round 6 entries (`paid-supplement-draft.md:9`, limitation L17). | Old: `This report does not answer it: no arm compared plans with direct note writing, roles with one generalist, or models with each other at a matched budget.` New: `This report does not answer it: no arm compared plans with direct note writing, or models with each other, at a matched budget. One registered contrast, the paid supplement's role route (arm C) against one-shot plans at a matched median cost (arm D), is part of the RC1 runs; like every RC1 result it is exploratory and is held in Section 5.13.` |
| 2 | "No arm compares plans with direct note writing, roles with one generalist" (66, Introduction, E04) | As fix 1 | **Fix needed: contradicts registered text (Overstated).** Same as fix 1. | Old: `No arm compares plans with direct note writing, roles with one generalist, or models with each other at a matched budget.` New: `No arm compares plans with direct note writing, or models with each other, at a matched budget. The one registered matched-budget contrast of roles against one-shot plans (paid supplement arm C against arm D) is part of RC1, is exploratory, and is held in Section 5.13.` |
| 3 | "5. That roles, tools, critics or several agents help." (987, Section 9, E15) | As fix 1; no RC1 outcome | **Fix needed: contradicts registered text; states an RC1 fact before the runs end.** "Those comparisons did not run at matched budget" is false for arm C against arm D, which item 34 schedules. | Old: `5. That roles, tools, critics or several agents help. Those comparisons did not run at matched budget.` New: `5. That roles, tools, critics or several agents help. Apart from the paid supplement's exploratory arm C against arm D (Section 5.13), those comparisons did not run at matched budget.` |
| 4 | "Items 26-31 (2026-12-08) and 32-34 (2026-12-09, on the main branch)" (428, Section 4.5, E08) | Consistency with deviations 23-35 | **Fix needed: Stale.** Main now has item 35 (2026-12-09): the RP-031 and paid-supplement model pinned (`claude-opus-5-5`) without a live `connect` selection; results exploratory. It touches SLOT G and is not named anywhere in the manuscript. | Old: `Items 26-31 (2026-12-08) and 32-34 (2026-12-09, on the main branch) concern the RC1 runs.` New: `Items 26-31 (2026-12-08) and 32-35 (2026-12-09, on the main branch) concern the RC1 runs.` |
| 5 | "Arms A+B, D and C as run under items 32-34" (768, SLOT G, E11) | As fix 4 | **Fix needed: Stale.** Item 35 governs the same arms. | Old: `Arms A+B, D and C as run under items 32-34;` New: `Arms A+B, D and C as run under items 32-35;` |
| 6 | Disclosure table, last row "34 \| Arm C admitted on measured cost" (786, E11) | As fix 4 | **Fix needed: Stale (row missing).** | Old: (none; after the row for item 34). New row: `\| 35 \| The model was pinned by id (newest Opus in the official list on 2026-12-09) at the preflight and on every paid command line, with a per-line check of requested and served ids, instead of a live connect selection; results exploratory \| SLOT G \|` |
| 7 | "The RC1 runs used a different build: the frozen release-candidate build" (396, Section 4.2, SLOT B, E07) | No RC1 outcome; registered texts | **Fix needed: Overstated (tense and scope).** The runs had not ended (5.13), so "used" states a fact about all runs in advance. The Round 8 plan section 2.1 allows a minimal isolated change during RC1 if the version and affected runs are recorded. The slot itself already asks for the build "as recorded per run". | Old: ``The RC1 runs used a different build: the frozen release-candidate build, not `f30c9b8d`.`` New: ``The RC1 runs use a different build from `f30c9b8d`: the frozen release-candidate build, unless a run's own record names another.`` |
| 8 | "The RC1 exploratory runs (the 42 Round 6 entries, the paid supplement and RP-031, on the frozen release-candidate build)" (40, abstract SLOT A, E03) | No RC1 outcome; G3 | **Fix needed (minor): Overstated.** E43 and E63 are declared not run (G3; SLOT H), and the build caveat of fix 7 applies. | Old: `The RC1 exploratory runs (the 42 Round 6 entries, the paid supplement and RP-031, on the frozen release-candidate build) had not ended when this text was written.` New: `The RC1 exploratory runs (the 42 Round 6 entries, two of them declared not run, the paid supplement and RP-031, planned on the frozen release-candidate build) had not ended when this text was written.` |
| 9 | "4 on syntax (all after truncated earlier turns)" (584-585, Section 5.8, R04) | Number vs source | **Fix needed (minor): raw-only qualifier unmarked.** REV-04 row 5 classes "the 4 syntax failures came after truncated earlier turns" as raw only, like the 37's reasons. R04 marked the 37 but not this clause. The count 4 itself is committed (taxonomy `unbindable:status_failed` 37/9; parse codes 4). | Old: `4 on syntax` + newline + `(all after truncated earlier turns), 3 on unknown names` New: `4 on syntax` + newline + `(all after truncated earlier turns, also by the lost error strings), 3 on unknown names` |
| 10 | "A standard MIDI file does not keep the chord map" (965, Section 8 limitation 16, E14) | Consistency with L02 and REV-17 leftover fix 4 | **Fix needed (minor): Inconsistent.** L02 changed Section 3.8 to say the loss is the writer's choice, not a format limit ([rev17-leftover-fixes.md](rev17-leftover-fixes.md) fix 4; `src/midi/smf.cpp` at f30c9b8d writes only track names (FF 03) and section markers (FF 06); HEAD adds only the V3 `mg:key` text event). Limitation 16 still blames the format. | Old: `A standard MIDI file does not keep the chord map, motif records, planned section energy and tension, or track roles (Section 3.8),` New: `Our MIDI export does not write the chord map, motif records, planned section energy and tension, or track roles (Section 3.8),` |
| 11 | "were read from the raw MG-286 cell file on 2026-12-03" (590, Section 5.8, R01) | Date vs source | **Fix needed (minor): time zone unstated.** The read is from pass 3 (9c03fd8f5, 2026-12-03 19:49 EST). Deviation 22 dates pass 3 under "2026-12-04 (UTC)"; deviation 23 says the files were "last read on 2026-12-03 (X8)". Both are right in their zones; a reader may see a conflict. | Old: `were read from the raw MG-286 cell file on 2026-12-03.` New: `were read from the raw MG-286 cell file on 2026-12-03 (EST; 2026-12-04 UTC).` |

## Checked and correct

| Edit | Anchor phrase | Sentences | Checks and sources | Verdict |
|---|---|---|---|---|
| E01 | "Internal RC1 exploratory research - not for submission." | 13 | Title and banner as plan 2.2; old title kept verbatim (diff `-` line 1). "about 400 run slots" (`rev14-candidate-studies.md:19`; plan line 10); "400 USD cap" (rev18 line 30); "simulated, AI-assisted" (manuscript 7.1, line 832-834); "one Windows host" (CLAUDE.md platforms; G1); "not answered ... passes unchanged" (plan 1.1; G1) | correct |
| E02 | "This is an internal exploratory report, not for submission." | 4 of 5 | Paraphrase of `researchquestions.md:3` is faithful; "passes unchanged" (plan 1.1). The fifth sentence is fix 1 | correct (one sentence in fix 1) |
| R06 | "58 (Section 5.8) needed a second validator-guided repair" | 1 | REV-04 4d short form; 58 is raw-only and 5.8 now says so (R01) | correct |
| E03 | "Their place is held by empty slots (Section 5.13); no outcome is predicted." | 3 of 4 | Slot text only; "42 frozen entries" (rev11 REG row). First sentence is fix 8 | correct (one sentence in fix 8) |
| E04 | "What this report answers, and what it does not." | 13 of 14 | Quote verbatim from `researchquestions.md:3`; "registered names ('primary', 'family')" (plan 2.1); Section 9 and 5.13 pointers resolve. One sentence is fix 2 | correct (one sentence in fix 2) |
| E05, E06 | "This report covers a system and an offline audit."; "X1 and X4 checked generic properties" | 2 | Wording only; allowed verbs (plan 2.1) | correct |
| L02 | "MIDI export also drops plan fields." | 2 | `src/midi/smf.cpp` at f30c9b8d: meta events written are FF 03 (names) and FF 06 (section labels) only; no FF 01/FF 7F for plan fields, no sidecar. SMF has no standard event for them (rev17-leftover-fixes section 1; the RP-001 PDF is not cached, so this rests on the message layout) | correct |
| E07 | "[RC1 SLOT B, empty: candidate SHA, toolchain, run window and operator environment as recorded per run.]" | 1 of 2 | Slot text. Other sentence is fix 7 | correct (one in fix 7) |
| E08 | "items 23-25 record the regenerated recorded corpus (X38), a new sample, not a restore." | 2 of 3 | Deviation 23 ("a new sample from a later build"), 24 (funding), 25 (Phase B); "Section 5.13 names each one" holds for 26-34. Other sentence is fix 4 | correct (one in fix 4) |
| E09 | "Reading the planned set. All results below are exploratory and descriptive." | 4 | Wording; no "confirmatory" | correct |
| R04 | "37 failed with no compiler diagnostic" | 1 (clause in fix 9) | 46 = 37 + 9 (`mgl-error-taxonomy.json` records.by_grade `unbindable:status_failed`: 37 without, 9 with diagnostics); census `status_failed` 46; reason words raw-only and so marked | correct (adjacent clause in fix 9) |
| R01 | "No committed result file holds these counts, so they can no longer be re-verified." | 4 of 5 | Deviation 23 (missing 2026-12-07; raw-only figures marked not re-verifiable); REV-04 rows 7-10; 187 inputs hashed (`exp/x8-results.md:10`; x8-results.json manifest). Date sentence is fix 11 | correct (one in fix 11) |
| R02 | Table 5a, "X8 denominators" | 6 | 229 = 56+55+59+59 (x8-results.json `recorded_cells`; `recorded_llm_cell_keys_unique` 229); 183 = 54+55+46+28 (`recorded_ok`); 46 and 37/4/3/2 (taxonomy; REV-04 section 3); 48+77+58 = 183, raw-only and so marked; 176 + 7 = 183 (m5 per_arm; manifest names) | correct |
| R03 | "A regenerated corpus (X38, deviations 23-25) reran the same prompts" | 4 | Deviation 23 (same prompts, settings, seeds, turn structure; new names and hashes; reported beside originals as a new sample); "two later builds": 6d4cc7969 and 17c4a82bd (`docs/lab/round7/x38-verification-2026-12-08.md:14-23`); tools arm seed 7 only (deviation 25; same file line 17) | correct |
| R05, R07 | "58 (a count from the raw record, which was lost and cannot be re-checked)" | 2 | REV-04 4d; deviation 23 | correct |
| E10 | "Holm-significant in that study's own analysis; read here as exploratory" | 1 | `paper/baseline.md:144`: "mean -0.152, r -0.920, Holm rejected"; numbers unchanged | correct |
| E11 | "No RC1 result is reported or predicted in this version." | 33 of 36 | Slots C-H match plan 2.8; 17 primaries (rev11 E39 row; MAT:40); SLOT D entry types check / census / by_construction (rev11 rows E01, E07, E26, E34, E35, E36, E41, E46, E49); E43 and E63 not run, holdout sealed (G3; rev11 rows E43, E63); E32 part 2 (item 29); RP-031 has no test (`rp031-protocol.md:8, :50`). Disclosure rows 26-34 match items 26-34 in substance: 26 lists the same 13 entries; 27 (main-01, five copy types, no statistic); 28 (from 2026-12-06, 1 of 672); 29; 30 (30 runs, clean-4, exit codes only); 31 (2 of 288, logs unread); 32 (600 s, never resent); 33 (1.00 USD margin, cap 30, only lowers n); 34 (measured cost; exploratory). SLOT G and the missing row 35 are fixes 5 and 6 | correct (two in fixes 5-6) |
| E12, E13, R08 | "[RC1 SLOT I, empty ..."; "Earlier, while a submission was still planned"; "that count also rests on the lost raw record" | 3 | Slot text; 7.1 facts unchanged; 125 = 48 + 77 (REV-04 row 10, raw-only) | correct |
| E14 15 | "Thin direct literature for some claims (REV-09 audit of the 392 counted links)" | 4 | `rev09-evidence-separation.md`: 392 links (:13, :25); weakest C07, C09, C08, C19, C03 in that order (section 3); C12 direct all T3/T4 (:102); 8 of 80 reasons with no direct work, same 8 ids, minimum met by analogous or background sources (:209) | correct |
| E14 16 | "Only 8 of the 124 metrics in the current registry (110 in the unpinned inventory above)" | 4 of 5 | `rev12-metric-validity.md:40-41` (124 vs 110), :437-439 (8 metrics, MG-287 and X6; own outputs only); limitation 4 still says 71 of 110. The SMF sentence is fix 10 | correct (one in fix 10) |
| R11 17, 18 | "The X8 inputs are lost." | 5 | Deviation 23 (2026-12-07); REV-04 rows 7-10; deviation 23-25 for X38 | correct |
| E15 | "This internal report does not claim:" | 31 of 32 | Items 1-20 verbatim from plan section 3. Item 3: 79 of 183 = 38+23+5+13 (x8-results.json `plans_with_unrealized_note`); item 4 (harness 2 repairs, product 1: deviation 22); item 12 (one command-line principal: manuscript :110, :501); item 18 (G1); item 20 (G1, rev14 section 0). Item 5 is fix 3 | correct (one in fix 3) |
| E16 | "The registered primary question stays unanswered here" | 1 | Plan 1.1; G1 | correct |
| E17, E18, E19 | "(internal; no public URL for this report)"; "This report will not be submitted"; "This internal report has no target venue." | 5 | Wording; facts after them unchanged | correct |
| R10, L01 | "regenerated its results until the inputs were lost (deviation 23)"; "Every deterministic result (X1, X4 and X5)" | 4 | Deviation 23; the byte-for-byte repetition sentence entered the manuscript on 2026-12-03 (f51672018), before the loss | correct |
| R09 | "The repair-turn paragraph, the tool-call counts and the generation timestamps cannot be re-verified" | 2 | REV-04 rows 7-9, 26 (raw); row 25 (code distance from git) | correct |
| E20, E21, E22 | "checked the plan's commit order"; "a test fixed in a plan before the run"; "(2026-12-09: superseded." | 3 | Wording only | correct |

## Notes for the full REV-17 rerun

- Fixes 1-3 also apply to [rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) sections 1.1 and 3
  (claims-not-made item 5), from which the manuscript text was copied.
- Fixes 4-6 follow from item 35 reaching main after REV-06 ran. When main is next merged into `research/paper`,
  check again for any item after 35.
- The section 9 tail now uses both "400 USD study" and "$400 study" (items 20 and the closing note). That is defined
  and not wrong; one name would read better.
