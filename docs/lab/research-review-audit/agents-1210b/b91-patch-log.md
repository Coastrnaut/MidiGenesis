# b91: patch log for the b44 entries skipped by b71 (2026-12-10)

Doc-only research agent, research/paper after the merge of main at aff430e89 (deviations.md now holds items 42-50).
Applied the entries of `agents-1210b/b44-manuscript-patch-queue.md` that `b71-patch-log.md` skipped and whose blockers
are now resolved. Nothing was built, run, sent or committed. Outcome-blind: no RC1 or later-study value was inserted;
every slot stays empty. No frozen or registered file was edited (deviations.md, v2/*, candidate-studies.md and the
generated files untouched; deviation items are cited by number only).

Method: one script pass over `docs/lab/paper/manuscript.md` with CRLF normalised to LF. Every old text was counted
against the file before any edit (each exactly once), then the entries were applied in b44 dependency order (Q01, Q02,
Q06, Q07, Q08, then Block 3 in file order with Q24 after Q08). The file was written back with CRLF (1638 CRLF, 0 bare LF
or CR; `file` reports CRLF). Only manuscript.md was edited.

## Prerequisite status at this pass

| Id | Status | Effect |
|---|---|---|
| PRE-1 | resolved: items 42-50 present (42 corpus, 43 T2, 44 T1b, 45 RR, 46 E32 re-analysis, 47 RR-1 split, 48 protocol O, 49 E44 analysis-only rerun, 50 T1b line 2 segments) | Q01, Q02, Q06, Q07 unblocked |
| PRE-2 | resolved: protocol O is item 48 | Q01 |
| PRE-3 | **open**: no deviation item for E31 (rulings §42 notes 1 and 3, exits, §49) or E52 (§38); the only E31 item is 30 (development contact) | Q03, Q04, Q05 stay skipped |
| PRE-4 | **open**: no CS-12 row in `docs/lab/paper/candidate-studies.md` | Q09, Q38 stay skipped |
| PRE-5 | not run (tool run, for the lead) | Q55 |

## Counts

- Entries in scope (b71's skipped list): 24.
- **Applied: 18** (Q01, Q02, Q06, Q07, Q08, Q10, Q11, Q16, Q19, Q24, Q26, Q27, Q30, Q31, Q32, Q39, Q40, Q41), all in
  manuscript.md.
- **Skipped: 6**: Q03, Q04, Q05 (PRE-3); Q09, Q38 (PRE-4); Q55 (regeneration, for the lead).
- Old text missing or not unique: 0. Adapted to moved text: 2 (Q30, Q31). Item numbers filled beyond b44's text: 3
  (Q01 T1b with item 50, Q01 RR and Q07 with item 47).

## Log

| Q | Result | Note |
|---|---|---|
| Q01 | applied | b44 3.1 text after the Table 11 "new" row; creates `### 6.4`, slots K and L. `<item N>` filled as item 48. T1b cites "items 44 and 50" (50 splits T1b line 2), RR cites "items 45 and 47" (47 amends 45). Q37's forward reference to Section 6.4 now resolves |
| Q02 | applied | rows 42-46 after row 36, as source (b7 M20). Rows 47-50 have no source text in b7/b44 and were not added (see follow-up 2) |
| Q03 | skipped | PRE-3 open: E31 items <n1>-<n3> and E52 item <n4> not assigned in deviations.md |
| Q04 | skipped | PRE-3 open (b44 lists it as a dependency: <last> may change when E31/E52 items arrive). Also: the highest item is now 50, but neither b7 M15 nor b44 summarises items 47-50, so "26-50" would overstate the summary and "26-46" would understate the item list. b7 M14 says apply only with M15 |
| Q05 | skipped | PRE-3 open (its append clause); kept paired with Q04 per b7 M14, and its text covers items 42-46 only (see follow-up 2) |
| Q06 | applied | b7 M17 at the end of Slot E; old text (two lines) once |
| Q07 | applied | b7 M18 with "(items 45 and 47)" in place of "(item 45)" |
| Q08 | applied | b44 3.3 merged text (Slot H: E32 pointer, E31 no-source parts with the §49 cause, E52 design finding) |
| Q09 | skipped | PRE-4 open: CS-12 row absent from candidate-studies.md |
| Q10 | applied | b7 M1 |
| Q11 | applied | b7 M2 |
| Q16 | applied | b7 M7 |
| Q19 | applied | b7 M10 |
| Q24 | applied | b38 2.1 Slot E text, after Q08 (its "(SLOT H)" pointer resolves to Q08's text) |
| Q26 | applied | b44 3.4 first part only. The optional CSyMR/ScoreSpeak clause was not applied: neither work is in bibliography.bib |
| Q27 | applied | b7 M24 |
| Q30 | applied, adapted | b7 M27 assumed Slot J was item 19; 8.2 now has item 19 (silent offline fallback) and item 20 (Slot J). The two new items are numbered 21 and 22 after item 20, so no existing number changes. In item 22 "The only listening is" reads "The only listening planned is", in line with 8.2 item 16 (session planned and not run, rulings §66, §67) |
| Q31 | applied, adapted | Section 9 item 5 now continues after its first sentence ("Apart from the paid supplement's arm C against arm D ... did not run at matched budget."). The b44 3.5 sentence was appended at the end of item 5, not after its first sentence, so the "Apart from" sentence still follows the claim it qualifies. Old text used: "at a matched budget (Section 6), those comparisons did not run at matched budget." (once) |
| Q32 | applied | b7 M29: Section 9 items 21-24 (the list still ended at 20). Item 24 applied as written (Q66 undecided, as in b71) |
| Q38 | skipped | depends on Q09 (names CS-12), PRE-4 open |
| Q39 | applied | b7 M36 |
| Q40 | applied | b7 M37 |
| Q41 | applied | b7 M38 |
| Q55 | skipped | regeneration (PRE-5), not a text patch; for the lead (follow-up 1) |

## Follow-ups for the research lead

1. Q55 / PRE-5 (still owed from b71): run `docs/lab/paper/tools/integrate.py` once and `build_sources.py --offline` once,
   then check the C05 and C18 outline lines named in b44 Q55. Then PRE-6: governance/docs ctest through the build token
   on the merged result before any merge request.
2. Items 47-50 have no Table 11 row and no Section 4.5 summary sentence in any source proposal. 47 (RR-1 split) and 50
   (T1b line 2 segments) are cited in Section 6.4 now; 48 (protocol O) is cited in Section 6.4; 49 (E44 analysis-only
   rerun) is described in Slot D but has no Table 11 row. A short proposal for rows 47-50 and the matching summary
   sentence is owed; Q04 and Q05 can then be applied in one pass with it.
3. PRE-3: once the lead numbers the E31 and E52 items, apply Q03 (b44 3.2), Q04 (last = highest item then) and Q05
   (with its append clause).
4. PRE-4: add the CS-12 row to candidate-studies.md (b7 M35 reason), then apply Q09 and Q38.
5. Unrelated working-tree changes seen during this pass (`agents-1210b/b76/r19-28-preregistration-coverage.md`,
   `b76/r19-32-readiness-register.md`) are another agent's; not touched here.
