# Recheck of recorded numbers: RP-431, RP-493, RP-660, RP-668, RP-767, RP-775

Date: 2026-12-22 (EST). Nothing was built or run except small counting scripts, and no recorded text was changed.
The table with every number, its source and the check is `rp-recheck-results.tsv` (45 rows).
"Pin" means commit f91f77541 for the review records and f30c9b8d for the paper's first build.
No number needed a closed source.

## Result per item

| Item | Acceptance | Why |
|---|---|---|
| RP-431 | Met, once M1 is corrected | Every count was found in its record and has a denominator. One finding reads the statistics output wrongly. The claim about main-13 and main-15 agrees between texts; testing it again needs a build. |
| RP-493 | Met | Each figure was recomputed, read from its record, or marked with the reason it cannot be verified. M2 is a rounding problem. The run folders and raw log of the speed comparison were not found, so that part rests on its report. |
| RP-660 | Met | The X4 counts were recounted. The 360 unlogged runs left no record; the number follows from 360 logged runs and a script that repeats each one. The same-binary test on a second machine still has 0 runs. |
| RP-668 | **Not met** | Every count has a source, but three findings have no row in the paper's mismatch table (M4). M3 and M5 are also open. |
| RP-767 | Met | All seven counts were recomputed and agree. |
| RP-775 | Met | Both tallies hold, with the denominators below. |

## Mismatches and the text to change

**M1. RP-431, finding 3, in `docs/lab/paper/ledger.json`.** 0.881 is not a correlation. It is how often a 95%
interval covered the true value in one simulated case.
- Now: "B98 stats_r8 output: DIFF, correlation 0.881, p 0.0000, +0.000 corr rows; denominator not stated in source."
- Change to: "B98 stats_r8 output: method 10 differs from the published table in 1 of 18 rows (a misprint in the
  published table); its lowest interval coverage, 0.881, is at n = 100 and D = d = 0.02 (2,000 simulated tables); both
  correlations are 0.000 in 12 of 25 extension scenarios."

**M2. RP-493, runner speed, in `docs/lab/research-review-audit/rev11-limitations-register.md`, lines 261, 459 and 531.**
The recorded times give 2.45 for E06 and 2.73 for E29.
- Line 261, now: "The new runner is about 2.5x slower (E29 2574 s)". Change to: "The new runner is about 2.7x slower
  (E29 2574 s against 943 s)".
- Lines 459 and 531, now: "about 2.5x slower". Change to: "2.45x (E06) and 2.73x (E29) slower".
- `docs/lab/paper/findings-backlog.md:280`, now: "about 2.5x slower". Change to: "about 2.5x to 2.7x slower".
- The E06 lines (register line 166, `experiments.md:674`) are right.

**M3. RP-668, parameter sweep, in `docs/lab/paper/technical-report.md:2784`.** The 2,592 runs include 324 runs of a
reference engine, `contour_arch`.
- Now: "2,592 + 96 offline runs of 7 lead engines in 4 songs"
- Change to: "2,592 + 96 offline runs in 4 songs: 7 lead engines (2,268 + 96 runs) and one reference engine (324 runs)"

**M4. RP-668, rows missing from `docs/lab/round6/paper-code-mismatches.md`.** All three are fixed. Add:
- "README tool count: the pinned README says 69 MCP tools; the pinned catalogue and source have 70. Status: fixed; both
  now say 83."
- "`search_cadence_target` with `phrase_bars = 3` in 3/4 failed in 27 of 27 runs. Status: fixed on main at b11d304c1e
  (MG-621)."
- "FB-028: a D minor plan sounded F# above F in arms A1 and A2 (P001, seed 2026). Status: fixed, MG-1108 recorded
  pass at 5bb6d3c082."

**M5. RP-668, statements that are out of date.** The numbers in them are right.
- `technical-report.md:476-477`, now: "So this count was not re-taken on the pinned build, and the discrepancy is
  unresolved." Change to: "The catalogue committed at the pin lists 70 tools and the pinned source defines all 70, so
  the README's 69 was wrong." Lines 1906, 2732-2734 and 2910 repeat the open question and need the same change.
- `technical-report.md:662`, now: "the generated model reference still omits four". Change to: "the generated model
  reference omitted four until c68c9b4d". Line 675 already says they were added.
- `paper-code-mismatches.md:234`, now: "model-reference.md generator follow-up pending". Change to:
  "model-reference.md covers the four since c68c9b4d".
- `findings-backlog.md:387`, FB-028 status, now: "no row there and no backlog row". Change to: "MG-1108, recorded pass".

## Denominators that were missing

- **Eight lost notes:** 8 of 225,412 notes, in 2 of 183 plans.
- **Seed-sensitive songs:** 2 of 24, by the text.
- **FB-028:** 2 of 3 arms, one prompt, one seed.
- **Missed performance targets:** 11 of 30 checks, on 7 of 21 measures, in the second recorded run on one busy host.
- **Identical feature-map files:** 52 of 474 have a twin. They form 22 groups, so 30 files are surplus.
- **TIDE hand count:** 2 of 6 holds if the chords are stretched with the melody. If they keep their own speed, it is 3 of 6.

## Not checked

- Which songs are seed-sensitive, and the 39 of 110 metrics: both need a program run.
- The rebuilt files: only the count of 7 differing files is stored, not their hashes.
- The sweep outputs: deleted on 2026-12-05. Only the design was recounted.
- The raw benchmark reports behind the performance table.
- The Codex review rows that some findings cite: closed to this work. Each finding was checked in the file it points to.
