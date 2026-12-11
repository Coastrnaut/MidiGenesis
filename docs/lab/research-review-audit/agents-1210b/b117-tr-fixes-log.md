# b117: technical report fixes from the b115 line review

Doc-only research agent, 2026-12-10. Input: `agents-1210b/b115-tr-line-review.md` (24 findings). Edited:
`docs/lab/paper/technical-report.md` (LF kept) and `docs/lab/paper/manuscript.md` (one change, CRLF kept). Outcome-blind:
no run output, result table or result file opened; rulings read only §97-§99 by line range; no holdout path touched; no
frozen file edited; no commit.

## Counts

| State | Count | Findings |
|---|---|---|
| Applied | 21 | 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 13, 14, 15, 16, 17, 18, 20, 21, 22, 23, 24 |
| Partial | 2 | 9 (TR fixed; `fact-fixes.md` not), 12 (merged; one reconciled pair noted below) |
| Not applied | 1 | 19 |

## Per finding

1. **Applied.** Section 7.2 M-2 input now reads "no label (<reason>)", counted as `mixed` per `v2/decision-rules.md`
   M-2 (checked at its lines 71-73). E43/E63 kept as the reason 'holdout sealed' inside the new wording (rulings §97).
2. **Applied.** M-3: E26 not run, so O-1 gives 'holds' (no link) for every entry; no deviation-log row (rule checked at
   `decision-rules.md` lines 74-75).
3. **Applied.** Section 6.11 item 1 replaced with the reviewer's text; checked against Table T14 (9 of 46 with a
   diagnostic, 37 without) and Table T15 (`maxRepairs = 2`). Table T10's P1a row ("after one repair turn") is correct for
   the product and was kept.
4. **Applied.** Section 7.2 last paragraph: no pooling, no grade; P2 apart from O with one labelled sensitivity row
   (rulings §99(a)).
5. **Applied.** Method-8 label rule added after "...rule RL-1)." (matches manuscript Section 6.4, lines 1053-1056).
6. **Applied.** E32 outcome = line 1 (E32-r2); E32-r3-analysis a disclosed deviation (item 46), M-4 applies to it;
   planned rerun gives no grade input. Cited as manuscript Section 6.2, Slot E (where the three lines are; the review's
   line numbers 976-985 fall in Section 6.2).
7. **Applied.** Table T11 RQ18 row reworded to the manuscript's "could not estimate its registered contrasts".
8. **Applied.** Section 9.2 item 10: "recorded, not pinned ... (Section 2.4)"; the old "Hosted model versions cannot be
   pinned" sentence removed.
9. **Partial.** TR Section 10 "531" changed to "551" (sums of the five slices per the review). `paper/archive/review-wave2/fact-fixes.md:4`
   not edited: it is a dated RP-180 fix log (applied 2026-12-05) in the archive, so it is treated as a frozen record. A
   wording note against it is left to the research lead.
10. **Applied.** Both 62.24 USD sentences (Section 6.11 intro and after Table T10) replaced: harness-booked worst case,
    not billed spend; P1a Claude arm added 1.21 USD (`docs/lab/p1/PLAN.md:3` checked).
11. **Applied.** Section 11 gate counts marked as from the ledger entry, logs not committed (`v2/reproduction-C.md`).
12. **Partial (merge done; one pair reconciled).** The six "overlaps the text above until the content merge" comments
    were deleted, and every "pre-split" attribution in Sections 1.1-1.6 was removed:
    - The duplicate "Tool calls and edits" paragraph was removed. It said the same thing as "Tool calls" and "Edits"
      (IteraSong, WeaveMuse, MusicAgent, DAWZY, SeraEdit). MusiChat moved to the end of "Edits" and is marked
      "related work, not counted among the sixteen" (it has no Table T1 row).
    - Line 66 (cost as "many more calls" vs "token ratio"): same claim, merged into one sentence: "It makes many more
      calls, about 157x the tokens, and its components are not isolated".
    - Lines 218-219 (D.4 "neither Libretto nor StruSpec" vs 2.4 "none of the sixteen"): consistent, the broader claim
      contains the narrower. Merged as "None of the sixteen, Libretto and StruSpec included, reports ...".
    - Lines 80-83 (M6(GPT)3 ranking): handled by finding 13.
    - **Note, substance differed (lines 91-93):** the pre-split Section 2.1 called the later stages of ByteComposer,
      MuseCoco and Text2Score all "trained generators". The pre-split Appendix D.1 says ByteComposer's generator is GPT-4
      writing ABC or a trained TunesFormer-Plus sampler. Both contents are kept in one sentence without the attribution
      ("a trained generator in each, though for ByteComposer not only one: ..."). The research lead should confirm that
      this wording, rather than two attributed versions, is wanted.
13. **Applied.** M6(GPT)3 closest on the plan side; IteraSong closest on the tool side.
14. **Applied in both files.** TR Section 11 and manuscript reproducibility statement (former line 1715) now name E44 as
    not run of record, with E44-r2-analysis reported apart and not re-executed as a primary.
15. **Applied.** Now `docs/lab/round6/paper-code-mismatches.md` (exists).
16. **Applied.** "20 of items 1-23 ... (items 8 and 13 among them, in part)"; the separate "Items 8 and 13 are fixed in
    part." sentence was removed as redundant.
17. **Applied.** Table T2 row: "(118 at that commit; 110 in the unpinned inventory, 124 in the current registry)".
18. **Applied.** Table T10: "86 (lost raw record; deviation 23)".
19. **Not applied.** The proposed reason for O2's 1.00 is conditional on the MG-287 report, a result file; it was not
    opened under the outcome-blind rule, so the reason could not be confirmed and no reason was inferred. Open for the
    research lead.
20. **Applied.** Section 9.5: "can remove engine variance ... on the same build and machine".
21. **Applied.** Section 12.3 C20: "181 compared directly, 2 through a validated re-encoder".
22. **Applied.** "section 'Round 2', the second review wave".
23. **Applied.** "(draft rev 2, not frozen)" (file header checked).
24. **Applied.** "the 302 works then behind counted links (317 now; `paper/validation-report.md:7`)" (line 7 checked).

## Not touched

- `v2/decision-rules.md` (read only), `paper/archive/review-wave2/fact-fixes.md` (dated record).
- Other "pre-split" wording outside Sections 1.1-1.6 (Section 9 note, the Appendix B source comment) is outside finding 12.
