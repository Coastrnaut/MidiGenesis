# Technical report sync with tonight's REV results (2026-12-09)

Scope: `docs/lab/paper/technical-report.md` (TR) brought in line with REV-04, REV-09, REV-16 and REV-17 where it
covers the same ground. Only the TR and this log were edited. `manuscript.md` was not touched. No registered result
changed: every added number is copied from a committed REV file, which cites its own source file and line. Nothing
was built or run. LF line endings kept (0 CR bytes in the TR after the edits).

Sources (all in `docs/lab/research-review-audit/`):
- `rev04-x8-disclosure.md`, sections 3, 3a, 3b;
- `rev09-evidence-separation.md`, Summary and sections 5, 8, 9, 10;
- `rev16-pipeline-diagram.md`, sections 2-3;
- `rev17-tonight-recheck.md`, section 1 (W1-W5).

## Changes

| # | TR place | Old | New | Source |
|---|---|---|---|---|
| 1 | Header, "Numbering" | `(Tables T1-T12)` | `(Tables T1-T15)` | three new tables below |
| 2 | Section 2.1, after the six-step AI song flow | no units table | New intro paragraph, **Table T13** (units at each pipeline boundary, 9 stages: input unit, output unit, failure classes, counting unit, status) and a closing note on the offline path. Points to manuscript Figure 2 (committed at HEAD, manuscript line 458) | rev16 section 3 rows 1-9 (code lines at pin `f30c9b8d`); X1 pairs 72 / 60 and X5 57,529 events cross-checked against TR Sections 6.1 and 6.5; X4 320 cases = 4 x 80 in TR Table T4 |
| 3 | Section 6.8, first paragraph | `with two exceptions.` | `with three exceptions.` plus the sentence "Table T14 and the failure classes below it also use the committed corpus census and MGL error taxonomy (added 2026-12-09 from REV-04)." | rev04 section 3 (file list) |
| 4 | Section 6.8, after "Inputs per arm" | no flow table; failure classes not given | New paragraph "Denominator flow and failure classes", **Table T14** (13 rows: 229 recorded, 46 failed = 37 without diagnostic + 9 coded (4 syntax, 3 unknown names, 2 other), 183 accepted = 48 / 77 / 58 by repair turns, 176 scored in measure 5, 7 seed-99) with file:line per row, and a paragraph on the codes of the 9 coded failures, the P1 exclusions, the repair-turn timing and the limits of the derivation | rev04 section 3 (table and arithmetic), section 3a (codes by elimination; x8-results.json, corpus-census.json, mgl-error-taxonomy.json, p1/RESULTS.md, fact-audit-D.json:877). Spot-checked: x8-results.json:5-26, census:25, taxonomy:375-413, fact-audit-D.json:877 |
| 5 | Section 6.8, end of "Repair turns" paragraph | ended at "So this figure does not estimate how often the product would accept these plans." | Adds a pointer, **Table T15** (harness vs product: turns allowed 2 vs 1, repair content, 48 / 77 / 58 vs not measured) and the three consequences (58 would be refused by the product's limit; neither the 77 nor the 125 estimates the product; X8 is conditioned on harness acceptance) | rev04 section 3b. Product repair-content lines cited as `llm_song_plan.cpp:161-165` (rev16 row 4) rather than rev04's `155-166` (which quotes the manuscript's range); both are at f30c9b8d |
| 6 | Section 10, after "Citation health" | counting rule, bounds and unreviewed links not described | New paragraph "Counting rule, link count and unreviewed links" with four bullets: rule as applied (directness not a condition; indirect links reported apart; first integration already counted 126 of 201 indirect); cost (21 of 80 reasons would fail on direct links only); 392 against 120-300 (bounds a planning figure, only the two-link floor enforced, passed 300 at 3b955a8bb with 351, 239 if capped at 3, 153 beyond the third; 196 direct, 317 works, 59 of 80 reasons with two direct works); unreviewed links (RoCo C04-R3 and AGDebugger C05-R4, outside the 392 and uncounted; register now 10 unreviewed, none counted; totals unchanged) | rev09 sections 8, 9, 10, Summary and section 5. Spot-checked: validation-report.md:5-10 (392, 317, 10, 196), search-design.md:46, research.md:21, integrate.py:364 and :482, claim-evidence-matrix.csv:96 and :122. RoCo and AGDebugger named by DOI, not author-year, because the TR cites author-year only against the manuscript reference list, which does not list them |

## REV-17 wrong sentences (W1-W5)

The TR was searched for each old sentence and its key phrase ("test briefs", "had read RC1", "checked for overlap",
"releases the paid family" / "paid family", "H2, primary", "tested secondary", "withheld set"). None occurs in the
TR. The TR's only mention of the 400 USD study (Section 11, "The later 400 USD study needs its own artifact") is not
one of them. No change.

## Not changed (noted for the lead)

- TR Section 5.2 heading and lead say the deviations file has 31 entries on this branch and that entries 32-35 exist
  only on main. On this branch `docs/lab/paper/deviations.md` now runs to item 41 (line 254). This is outside the four
  REV sources of this task, so it was left as is.
- TR Section 9.2 limitation 7 ("Literature is mostly indirect") is a first-revision list and was left as written;
  the new Section 10 paragraph carries the counting rule.
