# Outline for a short main paper (R135, 2026-12-23)

**Result.** The main paper can shrink from about 49,500 words before the references to about 16,000. That is a third, as finding 14 of `manuscript-fresh-review-1223.md` asks.
About 13,000 words can go because the technical report or `deviations.md` already says the same. About 20,000 words stand only in the main paper (or fuller there) and must be copied before they are cut. Both are estimates from the ranges below.
Neither paper was edited. P = `paper/manuscript.md`, T = `paper/technical-report.md`, both at 7d02e50b67; the number is the line. Counts and overlap tables: `C:/GIT/MidiGenesis-tmp/research-r/R135/`.

**Decided by the lead, 2026-12-23: all four as proposed.** Text is copied to the technical report word for word before it is cut; every step is one commit and can be taken back.

**The four decisions, as they were put**
1. **Two papers would claim the same thing.** `mgchart-manuscript.md` 82-93 already has "Translation fidelity" and "Metric audit" as its primary claim. The owner's words of 2026-12-17 (`reframe-mgchart-study2.md` 1135) were about that work. Proposal: this paper says "recorded MGL plans" and "the metrics of the RC1 program", never "translation fidelity" alone, and cites the other paper once.
2. **Slot A** (P54-58, 198 words) stays word for word. Proposal: move it to the start of the new 5.5; the abstract keeps four numbers (42, 7, 10, 25). If it must stay in the abstract, the abstract needs 550 words, not 400.
3. **Slots D and G were worded by rulings.** Proposal: copy both whole into T; the short paper quotes only sentences that stand there.
4. **T grows** from 54,500 to about 72,000 words (estimate). Proposal: accept this; T is the log.

## 1. What the paper can carry

| | Claim | Evidence (P lines) | Never say |
|---|---|---|---|
| 1, main | Accepted plans give the same notes each time, but accepted is not realised: 183 of 183 repeat, 79 of 183 hold constructs that make no notes | 38-45, 806-818, 853-876, 720-731 | "faithful to the brief"; a success rate; byte identity as an achievement (it was expected, 40) |
| 2, main | Several of the system's own metrics fail basic checks (X6, X7, E41, E59, E64, earlier 11 failures) | 733-772, 954-964, 1095, 1100, 1155 | "39 metrics compute wrongly" (the cause is what the first MIDI file loses, 160) |
| 3 | Most refusals of single plans fall on rules that our language reference leaves out or shows in no example; the tool arm stopped at our own limit | 1029-1047, 1265 | a failure rate of a model, the product or the language (59) |
| 4 | The one registered matched-budget contrast (arm C against D) did not show higher adherence | 60-65, 97-100, 1268-1279 | "equal"; "roles do not help" |
| 5, optional | With the plan checker as a tool more plans were accepted per attempt, at about three times the cost; no gain at equal cost was shown | 1607 | "tools help"; pooling the three studies |

No claim on musical quality, on plans against direct notes, or on one model against another. The primary question stays open, with its wording unchanged (P88-93).

## 2. Section by section

The heading `## 5. Results` must stay exactly so (Section 4 below), so all results become 5.1 to 5.8. "Same" = T says it in substance; the share in brackets is the part that is word for word. "Rows" = rows of the number table.

| New section (words) | Stays, shortened, from P | Moves to T (rows) | Already in T | Can go |
|---|---|---|---|---|
| Front and status (150) | 1-10, 13-15 | - | T3-54 | 11-12, 16-20: next study, former planning batches |
| Abstract (400) | 22-51, 60-63 | - | - | 52-53, 64-65; Slot A: decision 2 |
| 1 Introduction (900) | 69-86, 88-101 in brief, 143-165, 169-184 | label table 125-137 (0-5) to T Section 5 | terms: T front matter | 103-124, 139-142: slots, item codes |
| 2 Related work (900) | 188-237, with Table 1 cut to systems with a plan or a replay | - (1) | T55-323, same and fuller | per-system detail |
| 3 System (1,300) | 3.1, 3.2, 3.3, 3.6, 3.7: one paragraph each; one table of parts with status | 377-385 merge checks, 401-408 seed and pair checks, 412-419 export losses (about 15) | T329-534 same (3.2: 43%) | Figure 2 (535-578, = T355-378), Table 3 (442-460) |
| 4 Method (1,300) | 4.1, 4.3, 4.4; **new 4.5 "What the models were told"** (300) from 781, 875, 1047, 1265, 1273, 1905 | 485-512 build of RC1, Slot B (13 for all of Section 4) | T696-839 same | 590-624: items 23-75 stand in `deviations.md` |
| 5.1 Recorded plans, X8 (1,400) | 775-788, 806-818, 853-876, 924-935 | 819-828, 915-923 (part of 243) | T1086-1342 same | 830-852, 877-913 to two sentences each |
| 5.2 Engine overlaps, X5 (300) | 720-731 | - | T1007-1044 same | - |
| 5.3 Repeats, parser, parameters, edits: X1-X4 (900) | one table; two sentences each from 646-717 | Table 10 (942-952) to T9.4 | T848-1005 same (5.4: 47% of its start) | 652-664 literature on repeats |
| 5.4 Audit of the metrics (1,800) | 733-772, 954-964, 1095, 1100, 1103-1111 **unchanged**, 1155, 1184-1190 | - (rows stay, 142 with X1-X5) | T1046-1129, T1344-1383, T1548-1564 same | 5.11, 5.12: one sentence each (T1385-1479) |
| 5.5 The 42 entries (900) | one table of ids by outcome; Slot A; E50 both rules 1170-1182; E04 with false positives 1162-1168; count 1192-1199 in full | tables of Slots D and E 1082-1101, 1122-1160 (411); 1345-1350 (18) | T1501-1546, T1566-1579, T1657-1713, T1755-1767 same, P is fuller: compare row by row | 1325-1343 (T16 has the rows) |
| 5.6 Paid cells and refusals (700) | 1029-1047 with the table | 1010-1023, 1048-1080 costs (129) | T1492-1499, T1572-1576 part | - |
| 5.7 Arms C, A, D, B (900) | 1261-1295 in one table and four paragraphs; 1315-1323 | all of 1219-1323 first (192) | no (T1952-1957 only points) | method notes 1225-1244 |
| 5.8 Later tool studies (500) | 1607; T1, RR-1 and P3 from Slot K | all of 6.4, 1415-1535 (201) | no (T1769-1772 only points) | - |
| 6 What it means, other explanations (900) | 1538-1569, 1658-1703 cut to claims 1-5 | 7.2 whole, 1570-1657 (92); 7.3 whole (0) | T2055-2080 part | - |
| 7 Limitations (1,300) | twelve: 1710-1736, items 2, 4-7, 14, 16, 17, 19 of 8.2; items 2-4, 6, 28-30 of 8.3 | 1755-1809, 1832-1891 (81); 1892-2064 (35) | T1804-1920; item 19 = T1924-1950 (95%) | - |
| 8 Claims not made (450) | 2065-2117, one line each | items 18-25 (6) | T1959-2031 same (items 1-16) | - |
| 9 Open tests (200) | 2125-2135 | 2136-2151 (3) | T1776-1796, T2033-2053 same | 2152-2241: next study, to `candidate-studies.md` (4) |
| Back matter (900) | 2242-2258, 2283-2290, 2311-2336 | Linux outcome 2259-2281 (24) | T2225-2286 part | - |
| Disclosures 6.3 (0; one pointer) | item numbers beside each result | - (10) | - | Table 11: full text in `deviations.md` |

Sum: about 16,100 words. "No" and "same" come from reading P and T; the shares come from a script that compares runs of six words. T2084-2224 and all of T after 2377 were not read, so "not in T" is **open** for those parts.
That `candidate-studies.md` covers all of 10.3 is also **open**: it has CS-1 to CS-12 (lines 298-613), but the sentences were not compared.

## 3. What must stay in the short paper

- **Failed cells in the denominators:** 46 of 229 (P783), 736 of 1,064 and one excluded cell (P1029-1043), "failed cells count 0" beside every arm result (P98, P1261-1295).
- **What has no result:** the 7 entries not run and the 10 not estimable, by id (P55, P1325-1343). E43 and E63 only as "not run, holdout sealed". The planned parts of E41 (24 songs) and E59 (guard checks) that were not run (P161, P1158, P1189).
- **Limits beside the result, in the same paragraph:** 58 of 183 needed one repair more than the product allows (P39); one plan has no notes (P871); the Qwen counts cannot be checked again (P796); 10 of 30 briefs differed (P99); the bound of two tool turns (P162); arm C ran after A, B and D (P98).
- **Different instructions:** 786 against 2,267 characters of rules, same reference of 7,376 characters (P1265); arm C's text had been tuned on the same 30 prompts (P1905); arm D had arm A's text and no repair (P1273).
- **What the models were told in X8:** 6,466 characters, eight examples, two of which show constructs that make no notes (P781, P875).
- **Arm C's description:** "model-written plan with model comments, edited by offline rules" (P1033). Never "songs written by roles".
- **Claims not made** (P2065-2117), no listening session (P9, P1871), and that every review was simulated (P8, P1737).

## 4. What the move breaks

- **A product test.** `tests/r6/paper/drift/drift.cpp` 182 and 703 stop when the line `## 5. Results` is missing from the manuscript. Keep that heading once. Its other headings are free.
- **Number table.** `manuscript-number-lineage.tsv` has 1,759 rows, found by the words around the number, not by the line. A moved number fails there until its row is moved to `technical-report-number-lineage.tsv`; a reworded sentence needs a new anchor. About 1,200 rows stand in ranges that move; about 550 in ranges that stay or are shortened.
- **Status check.** `paper/tools/integrate.py --check-papers` ignores everything after the first "## Merged from" heading (T2377). Put moved text before it, or its open and done sentences are no longer checked. Run it inside `docs/lab/paper` and name the ledger if the branch has none.
- **References inside P:** 307 to "Section(s)" (about 52 of them to the technical report), 67 to slots, 26 to tables, 125 to items or limitations. During the work leave each emptied heading in place with one line ("moved to technical report Section X"), so that all stay true. Renumber once, at the end, with a list old to new.
- **References to P from T:** 133 lines. Some would point in a circle after the move: T1488 and T2282 (Linux), T1769-1772 (Slot K), T1949, T1955-1957 (8.2, 8.3, Slot G), T1755-1756 (says where the narrowing after E59 stands). `experiments.md` has 10 such lines. Review pages and archives keep their old numbers: they cite a commit.
- **Works cited.** T has no list of its own (P2337-2485 serves both). Copy the list to T first, then cut P's. `paper/tools/build_sources.py` 729-779 says in which paper six works are cited: Cameron 2008 (P1423) and Zhang 2025b (P1682) move to T, and probably Fagerland 2013 (P530), Yuan 2025 and Kanishka 2026 (P339); Fiel Peres 2026 stands in the list (P2374), but no sentence before it names the work. `scripts/experiments/citations.py` checks only ids that stand in P, so T's ids are checked by `build_sources.py` alone.
- **Sentences that must not change:** P1103-1111; Slot A; the count under P1192-1199 never without "no margin, most narrow"; E04 never without its false positives; E50 with both rules; the three E32 lines (P1201-1207) together; the cost gap never as zero (P1223, P2021-2026); the labels "method 8" and "method 10" (P1420, P1966). Rulings §183 says that the manuscript carries the narrowing after E59, so it stays in 5.4 and 8.

## 5. Order of work

Each step is one commit and leaves both papers valid. The limit of an hour is an estimate from words and rows, not measured. After each step: `number_lineage.py` on both papers, `--check-papers`, `build_sources.py --check-release` (inside `docs/lab/paper`), and a search for the old heading numbers.
Rule for steps 2-13: copy to T word for word, move the rows, correct the pointers, cut in P, leave the one-line heading. No rewording in a moving step.

1. Decisions 1-4. Copy the list of works to T, before T2377. Compare T2084-2224 and T2377-3150 with the ranges marked "no".
2. 10.3 to `candidate-studies.md`, after comparing the sentences. 3. Table 11: compare with `deviations.md`, then cut.
4. Slot K table and notes (P1459-1522). 5. The rest of 6.4. 6. Slot G, method and tables (P1219-1260). 7. Slot G, the comparisons (P1261-1323): copy, keep P's text for now.
8. Slot D rows into T16. 9. Slot E rows, first half. 10. Slot E, second half, and H. 11. Slot C costs, Slot B and the Linux outcome.
12. 7.2 and 7.3. 13. 8.2, then 8.3 (two commits).
14. Shorten 2 and 3. 15. Shorten 4 and write "What the models were told". 16. 5.1-5.3. 17. 5.4. 18. 5.5 and 5.6. 19. 5.7 and 5.8.
20. Rewrite 6 to 9. 21. Introduction and abstract last. 22. Renumber with the list; turn T's 133 lines. 23. Cut P's list of works; correct the six entries. 24. A fresh reader who has not seen the long version.

After step 13 P has about 27,000 words (estimate) and is complete. If time ends there, nothing is lost.

## 6. Sample text (numbers from P; the line in brackets is for checking and does not go into the paper)

> **1. Introduction**
>
> Language models write music in several forms: every note as text, a program, edits to a score, or a song plan that other engines expand [24-25]. With a plan, a second program stands between the model and the music. It can accept a plan and still not play all of it. The scores it prints for the finished song can also mislead. We examine both on one system.
>
> In MidiGenesis, Claude or a local Qwen model writes a plan in MGL, a language whose syntax, names and ranges are checked. Seeded engines turn the plan into MIDI [25-27]. None of the sixteen systems we compared reports a replay test of what its language model wrote [28-29]. We ask two questions. Does an accepted plan give the same notes each time, and what in it never becomes notes? Do the system's own metrics pass basic checks?
>
> *Accepted plans repeat, but accepted is not realised.* We replayed the 183 plans that an earlier build had accepted, out of 229 recorded cells [38-39]. Every result was byte-identical on a second run and matched the earlier build's output, two of them after a change of the export format [39-40]. But 79 of the 183 plans held constructs that the compiler accepts and does not generate [43-44].
>
> *Several metrics fail basic checks.* The composite score ranked trivial chord and arpeggio patterns above all 24 test songs [159]. On the 7 metrics that every item has, the patterns still win more often than they lose, but not always [159]. Under a control that should change nothing, 39 metrics changed; a later check traced this to what the first MIDI file loses, mostly the track roles [159-160].
>
> *Many refusals may measure our instructions.* In the paid runs, 736 of 1,064 counted cells gave no accepted plan or song [58]. Of these, 119 stopped at our own limit of two tool turns, and most of the others broke rules that our language reference leaves out or shows in no example [58-59].
>
> *One registered comparison did not show a difference.* Plans from the product's role route did not score higher than the best ranked of ten single plans (shift 0.000, 95% interval 0.000 to 0.500, Holm-adjusted p = 0.117, 30 briefs, of which 10 differed) [59-61]. This does not show that the two are equal. The role route ran after the other arms, had other instructions and one repair call, and failed cells count 0 [61].
>
> All results are exploratory [9-10]. No listening result is reported [9], and we claim nothing about musical quality [35-36]. We do not know whether plans are better than direct note writing, because no arm compared them at a matched budget [34-35].
>
> **5. Results**
>
> All results below are exploratory and descriptive [640].
>
> **5.1 From an accepted plan to notes**
>
> In an earlier benchmark, both models wrote plans for 30 development prompts, with and without two read-only tools [775-777]. Every request carried the same instructions of 6,466 characters, with eight example plans [781]. Of 229 recorded cells, 46 failed and left no plan [783, 808-809]. We replayed the other 183. They were chosen because they had been accepted, so nothing here is a success rate [817]. Of the 183, 58 had needed a second repair, one more than the product allows [39].
>
> | | All | Claude direct | Claude, tools | Qwen direct | Qwen, tools |
> |---|---|---|---|---|---|
> | Recorded cells [808] | 229 | 56 | 55 | 59 | 59 |
> | Failed, no plan [809] | 46 | 2 | 0 | 13 | 31 |
> | Replayed; same bytes on a second run [857-862] | 183 | 54 | 55 | 46 | 28 |
> | Same notes after the way to a plan and back [857-862] | 181 | 54 | 55 | 46 | 26 |
> | Held constructs that make no notes [874] | 79 | 38 | 23 | 5 | 13 |
>
> The repeats were expected, because the language and the engines had not changed between the builds [40-41]. They show that a plan can be replayed, not that it follows the brief. One of the 183 plans gave a song with no notes [870-871].
>
> The last row is the main negative result. The constructs are energy-ramp ends and cadence goals [875]. Our language reference called energy ramps "not yet realized", yet one of its eight examples used an energy ramp and another a cadence goal. The 79 therefore describe our instructions and these models, not only the language [875].
>
> **5.2 Notes that a MIDI file cannot keep apart**
>
> The engines write overlapping notes of the same pitch on one track, in 22 of 24 generated projects and 2,505 of 57,529 notes (4.4%) [720-722]. MIDI export rewrites them without a message, and the way back to a plan drops them with a counted warning. Only 2 of the 24 projects came back with the same notes [723-724].
