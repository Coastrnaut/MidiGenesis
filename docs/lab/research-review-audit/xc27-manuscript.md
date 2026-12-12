# XC-27: final read of manuscript.md

Research, 2026-12-12 (EST). Read from start to finish by a reader who took no part in the writing. Read at bffb17a68.
The paper was not edited. Patches: [xc27-manuscript-patches.tsv](xc27-manuscript-patches.tsv), 50 rows (49 for the
manuscript, 1 for the README), each text found exactly once.

**Verdict: 0 blockers, 4 majors, 13 minors, and B15. The paper can be closed once the majors are patched.** No result number is
wrong inside the paper. The majors are old sentences about status: three say that filled slots are empty, one gives a wrong
reason for E15, and two sets describe the next study and the owner's listening as they stood before later decisions.
**One decision is needed from the research lead before applying M3** (the next study), see there.

## Major

| Id | Lines | Finding | Source |
|---|---|---|---|
| M1 | 114, 136, 999-1001 | "The paid comparisons are still an empty slot", "paid comparisons still held", and "Slot G, Slot I and Slots K and L are not filled in this version". All are filled or closed. The patch also says in which section each slot stands, because A, B, I, J, K and L are spread over five sections | Slots G, I, K, L in the paper; rulings §200, §201, §205 |
| M2 | 1863-1864 | "E15's third attempt timed out under load" contradicts Slot H (both full attempts completed every step; the evidence bundle failed) | items 65, 69; rulings §172 |
| M3 | 11-16, 34-35, 96-98, 1061, 1385, 1464, 1873-1878, 2054, 2064-2066, 2084, 2099-2112, 2152 | The next study is described by its old design (families F1 and F2, a 28 USD pilot, the funding-trigger rule) with a primary "not yet decided". Since 2026-12-10 there is a newer draft with one question (typed musical tools against the same plan-only workflow), and the owner confirmed that the old funding rule does not apply to it. On 2026-12-11 the owner held the study. The paper also calls the same study "H1" in Slot C and item 66 without saying so, and says there that it is "not run", while the abstract says that it comes next | rulings §107, §123, §135; `agents-1210b/b105/part-1-design-v7.1.md` sections 1-3; closing records section 1d; item 66 |
| M4 | 9, 163, 1484, 1818-1819, 1999, 2050-2051, 2157, 2237-2239 | "The only listening planned is the owner's own blind session", "limited evidence, reported apart". Slot L and Section 8.2 item 16 say that it was not held, that none is planned before the next study, and that a later one is private and not cited | Slot L; rulings §201; `xc28-owner-disposition-packet.md`, "Already decided" |

**M3, lead's decision.** The patches add a dated status note at the top of Section 10.3 and keep the old design text below it as a
record. They name the newer draft's question but no threshold, price or sample size. If the lead wants the newer draft
left out until it is registered, drop the M3 rows, but then the paper still says "not yet decided" and "28 USD", which no longer
matches the rulings. `candidate-studies.md` and technical report Section 9.3 may carry the same old wording; they were not checked line by line.

## Minor

| Id | Lines | Finding |
|---|---|---|
| m1 | 1009 | The rulings file is cited at a version that ends at §200, but the paper cites §203. The patch names 3fa2a3b87 (§1-§205). One correction note was added inside §1-§99, so "unchanged" was not exact |
| m2 | 1387 | Arm R "is to be produced". It is in the Slot G table |
| m3 | 1189-1190 | E32 rerun "planned, no result". The experiments have ended; it is a backlog item (Section 10.2) |
| m4 | 1227-1228 | A missing blank line makes the results heading of Slot G part of a bullet |
| m5 | 1243, 1250, 1263 | The three arm comparisons carry no label next to "higher" and the p values. Label added. Elsewhere the label stands at the slot or section level, and no other missing label was found that would mislead |
| m6 | 1404 | The study list says "is reported" for estimates that Slot K calls "not computed" (T1b, RR-1, protocol O, P2, P3) |
| m7 | 1429 | P3 "on key 3"; Section 8.3 item 22 and the Slot K note say two keys |
| m8 | 511 | "The same evening" has no date. It was 2026-12-09 (technical report, RC1 evidence build) |
| m9 | 2196 | "35 offline entries with a result"; Slot C counts 25 with a result and 35 with a valid outcome |
| m10 | 2116-2117 | RC1's sealed prompts are described as if the runs were still to come |
| m11 | 1969-1970 | The unexplained spend gap is given as two parts, "too". One sum (8.37 USD, the two printed amounts added) is easier |
| m12 | 248, 358, 494, 1337, 1360 | Words without a definition: MCP, "item 35", "quiet window", "PM session", lane, key 1-5, frozen ring, room |
| m13 | README, label table | The manuscript uses seven labels; the README lists six. Row added |

**B15 (from xc25-review.md): done for Section 4.5.** Lines 602-630 told the story of each later line ("row 74", "send floor",
"lane-process check"). They are cut to two short paragraphs. Nothing is lost: Table 11 has a row for every item. The provenance detail in
Section 4.2 and the Slot J list (Section 8.2 item 20) stay, because each item is used elsewhere.

## Left open, not patched

1. **README rule.** It says that *every paragraph* of the manuscript carries a label in its text. That is not so, and Section 1 promises
   less (each *finding* falls under a label). The lead decides whether the README sentence is softened.
2. **No conclusion section.** Section 7.1 does that work. This is only noted, because the brief asked for the conclusion to be compared.
3. **Slot K.** Six planned estimates are "not computed". That is honest and clear, but if the next study cites these lines as design
   input, the analyses are owed (slot-k-notes.md, open point 1).

## What was checked

- **Counts.** Recomputed from the paper's own tables, all agree: 42 entries = 25 + 10 + 7; 25 = 18 + 3 + 4; 15 + 3 = 18; 22 + 17 + 3
  classes; 50 run lines for 39 entries; 1,065 paid cells = 328 + 736 + 1; 462 cut answers; 146 songs; 501 index rows; 229 and 183
  X8 cells by arm and by repair turn; 79 unrealised; 176 scored; 898 relations; Slot K billed 638.97 and booked 4.76 USD; 23 audit
  items; 196 of 392 links.
- **Tests.** The 17 Holm values follow from the printed raw p values. The sign counts, zero differences and W+ in Slot G fit each other, the
  two-sided p values are twice the one-sided ones, and the shifts, intervals and costs are the same in the abstract, Sections 1, 6 and 9.
- **Supplement blocks.** The eight rows agree with `rp-paid-items.md`, and the text compares none of them as a test.
- **Strength of claims.** No "confirms", "proves" or "improves" about a result. No score is called musical quality. Slot G says that the
  score is mostly one check of the key.
- **Rights.** No copied passage, no quotation beyond a few words, no artist imitation. Prompt and answer text is not shown.
- **Dates.** End of the experiments, reproduction (none run) and the order of the three steps agree everywhere.

## Not checked

- No number was recomputed from raw run files, and no source paper was opened. References were read, not looked up.
- The technical report was searched for single facts only.
- One search in `research-review-audit` (for "REV-15") filtered sealed names only after the search, not inside the command as the rule asks. It printed no such path. It was not repeated.
