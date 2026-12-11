# B111: RC1 draft fixes log (applies b106)

Doc-only research agent, 2026-12-10 (EST). Applies the 22 findings of `b106-rc1-draft-review.md` to
`docs/lab/paper/manuscript.md` (M, CRLF kept) and `docs/lab/paper/technical-report.md` (TR, LF kept). Outcome-blind: no
run output, result file or sealed-set path was opened; no result value was added or inferred. Rulings read: §79-§99
only, by line range (§87, §94-§99 in full; others as headings). Nothing built, run or committed. Line numbers below are
for the edited working tree.

## Counts

| Status | Count | Ids |
|---|---:|---|
| Applied | 17 | F-01 to F-08, F-11 to F-15, F-17, F-18, F-21, F-22 |
| Partially applied | 4 | F-09, F-10, F-19, F-20 |
| Not applied | 1 | F-16 |
| **Total** | **22** | |

## Per finding

| Id | Status | What was done | New text |
|---|---|---|---|
| F-01 | applied | Section 6.4 method sentence replaced with the review's text (method 8 as printed; method 10 only as a labelled recomputation). | M:1053-1056 |
| F-02 | applied | T1 bullet and 8.3 item 14 last sentences replaced as proposed. | M:1063-1064; M:1441-1443 |
| F-03 | applied | Reproducibility statement: E26 not run, reason, no reproducibility claim, backlog pointer. | M:1723-1726 |
| F-04 | applied | "E26, " removed from Slot D list; Slot H adds E26 (not run of record, reason, §97-§98) and E44 (class D, final). | M:940; M:999-1002 |
| F-05 | applied | Section 9 item 25 added; Slot I placeholder adds the E26 sentence. | M:1565-1566; M:1209-1210 |
| F-06 | applied | TR 7.2 M-2 input rule appended; M-3 line replaced (not available, E26 not run; handling via decision rules or a D-1 deviation row). Row-field list unchanged. | TR:1483-1489 |
| F-07 | applied | Slot D gains the E39 run-of-record and E39-r2 stopped-attempt sentences (§94-§97). | M:949-956 |
| F-08 | applied | Single-entry-only re-execution guard appended to the Linux leg in both files. | M:1713-1716; TR:1966-1969 |
| F-09 | partially | Per the lead's instruction (§79 timing held to T6): only "under load" removed from 8.3 item 27; nothing added; the "[post-run: the rerun's status.]" marker kept. | M:1498-1499 |
| F-10 | partially | Same timing: "classed only when it ends" replaced by own row, class D, final (§87), no Holm, never pooled, not rerun (§79), plus a "[post-run: the rerun's status.]" marker. The rerun outcome words (rc=124, no build load, no output) were not added. | M:945-947 |
| F-11 | applied | One-run limit appended to Section 4.5 and Table 11 row 49. | M:562-563; M:1044 |
| F-12 | applied | Section 6.4 P-lane bullet written from the lead's brief (P1 key 4, optimised build 65bcd68d7 + p1-stream patch 0a05f7f21, cap 195 USD; P2 O/O-min pairs batches 01-02, key 5, cap 60 USD, apart from O; P3 RR more seeds, key 3, cap 60 USD; P5 5 USD cost/API pilot, key 5, pricing input only, optimised-build caveat; all exploratory, not evidence, never pooled; "not run (funds)"). Lane lists updated in the abstract, introduction, 8.3 item 31 and Section 9 item 21; 8.3 item 1 build sentence; TR pointer after Slot 7.2. | M:1078-1085; M:55, M:104-105, M:1514-1515, M:1557-1558; M:1381; TR:1517-1518 |
| F-13 | applied | "Earlier pilot P1 (`docs/lab/p1`, before RC1)" in M Section 5.8 text and TR; Table 7 source cells now say "the earlier pilot P1's results". | M:732, M:753-755; TR:1150 |
| F-14 | applied | 8.3 item 22: per-lane key map sentence (§86, §87) added before the post-run marker. | M:1477-1480 |
| F-15 | applied | 8.3 item 4: E39-r2 sub-runs of E06 and E29 are not records (§94-§96). | M:1391-1392 |
| F-16 | not applied | As the review itself says: no text before the lead's Table 11 append (§95 needs the owner's words). | none |
| F-17 | applied | "Round 8 agents" -> "development agents working on other branches"; E32 passage now "the E32 writer fix (c268946b9)"; "42 Round 6 entries" fixed under F-18. TR "Round 2" left (past review wave). | M:1390; M:980; M:54 |
| F-18 | applied | Not-run count replaced with the review's wording (E43/E63 holdout sealed; E26 and E44 by later ruling; Slot H). | M:54-55 |
| F-19 | partially | The four TR Newcombe mentions now name the method and code: method 10, `docs/lab/paper/exp/posthoc_genre.py` at aee015257 (cited in deviations.md item 11), not the stats library. No value changed. Note for the lead: that function applies the n/2 correction only when the phi numerator is positive and keeps a negative numerator unclipped, while b98 part 2 defines method 10 as max(eh - fg - n/2, 0); whether this matters for the four X2 intervals was not checked (no recomputation done). | TR:680, TR:727-728, TR:858, TR:893 |
| F-20 | partially | M:1039-1040 wording fixed via F-01 ("plain phi"; "corrected phi numerator; Newcombe 1998"). M:1642 left as the review says. TR wording "method 10" left as the code's own docstring (see F-19 note). | M:1053-1056 |
| F-21 | applied | Section 10.2 item 6 added (E26 post-release run, E44 offline profiling diagnostic, exploratory E32 rerun). | M:1602-1604 |
| F-22 | applied | Prose now "not run (holdout sealed)", with `holdout_sealed` kept only as the registered code, in M Slot E, M Slot H and TR 7.2 (the TR row now reads "not run (holdout sealed)"). | M:970-971; M:998; TR:1498-1499 |

## Notes

- §99 lets P2 show a pooled view with O only as a labelled sensitivity row; the M bullet follows the lead's brief
  ("reported apart from O, never pooled"). If the sensitivity row is wanted, the bullet needs one clause.
- The manuscript was briefly converted to LF by a `sed -i` step and restored with `unix2dos`; it is CRLF throughout
  (1,886 CR, 1,886 LF), and `git diff --stat` shows only the edited lines. TR stays LF.
- Lead note: posthoc_genre.py applies the n/2 correction only when eh > fg, as Newcombe method 10 and b98 part 2 (stats_r8.py:35-36) do; no discrepancy. P2 bullet amended to allow the one labelled pooled sensitivity row (rulings 99).
