# Paper v2 deviation log (rule D-1 of decision-rules.md)

One row per departure from `decision-rules.md` when it is applied to the Round 6 evidence pack. Empty until then.

| Date | Rule id | Reason or claim | Grade by rule | Grade used | Why | Lead |
|---|---|---|---|---|---|---|

## Pre-run analysis notes (recorded before any result; not departures from the decision rules)

| Date | Entry | Frozen text | Decision | Recorded by | Effect on grading |
|---|---|---|---|---|---|
| 2026-12-05 | E04 (R6-020) | "24 songs x 7 transforms x 4 sizes = 672 positives" | 670 of 672 plantings exist; 2 are refusals (ornament level 4, `transform.no_source`, MG-675 goldens). Primary: refused plantings are excluded from per-song recall and listed by song in the E04 result. Sensitivity: refusals count as misses (denominator 672). | Engineering, before any E04 run (MG-675 contract notes, R6-020 brief) | none by itself; the primary is the excluded form, and a disagreement between primary and sensitivity is reported with the E04 result |
| 2026-12-05 | E52 (R6-177/R6-176) | "contradiction cases (notes in key X, chord map in key Y at fifth, relative and tritone distance)" | The frozen fixture contract (theory-fixtures.md §9, MG-725) builds four cases: step (+2 semitones), relative, parallel and fifth; no tritone case exists. The chord-following rate is computed over the four built cases and reported per case; fifth and relative are the cases the entry names; tritone is not measured and is listed as not run in the E52 result. Found by the MG-736 blind red team. | Research, before any E52 run | none on the support predicate (the chord-following rate is a secondary metric); the per-case table shows which cases differ from the frozen wording |
| 2026-12-05 | E52 (R6-177) | "notes_only with Temperley 1999 and Albrecht-Shanahan 2013 profiles" | The Albrecht-Shanahan (`as`) arm is not run in Round 6 unless MG-876 verifies its 24 profile values against the published appendix (doi:10.1525/mp.2013.31.1.59) before E52 runs. Engineering lead decision, relayed by the PM: MG-736 ships `kk` and `temperley` only, `as` moves to MG-876 (theory-definitions §12.1 requires verification before entry; the MG-736 blind red team found the values only corroborated by two open implementations). If it is run, it is the whole-passage KS-style procedure with the AS 2013 profile, not the AS 2013 first/last-eight-measures model, and it is reported descriptively. The E52 result lists the arm as not run, or as run with the MG-876 verification commit. | Research, before any E52 run | none: the `as` arm is in no decision rule; the primary (`notes_only`, `kk`) and the Temperley arm are unchanged |
