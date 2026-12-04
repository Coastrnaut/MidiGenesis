# Status: RP-175 Round 6 power recheck

- State: implemented; Spec Kit workflow done (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
- Outputs:
  - docs/lab/round6/power-recheck.md
  - docs/lab/round6/tools/power_recheck.py (standalone; `python -I`; standard library; prints JSON; exit 0)
- Checks:
  - coverage 18 contrast + 3 reanalysis, none missing or extra
  - two runs byte-identical
  - checklists requirements.md 16/16 and stats.md 18/18 ticked (0 unticked)
  - tasks T001-T013 done (T012-T013 added by converge)
- Findings: 14 of 21 entries flagged and 7 OK. E08 can never pass at the round level. E63 power is 0.37 at the
  family level and 0.07 at the round level (from the entry's own precision sentence). Expected non-trivial
  round-level Holm passes: 7.6; P(at least 10) = 0.08.
- Not done here (lead): applying the fixes in docs/lab/round6/tools/r6_experiments.py and re-rendering; committing.

## Fixes applied

Applied 2026-12-03 in the generator (docs/lab/round6/tools/r6_experiments.py, blocks/a2, a5, a8, a10, a1,
r6_features.py) as decided by the lead; re-rendered with build_proposal.py; validate_round6.py 0 errors.
`python -I docs/lab/round6/tools/power_recheck.py` now analyses the entries as registered after the fixes (m_round =
17, round-level first step 0.05/17 = 0.0029; byte-identical on rerun); `--rp175` reproduces the original analysis
of power-recheck.md (14 flagged, 7.57 non-trivial expected Holm passes).

| Entry | Fix | After the fix (family / round) | Verdict |
|---|---|---|---|
| E02 | primary on a notes-only segmentation of the realised song (frozen scripts/r6/e02/segment_notes.py, plan SECTIONs ignored); flat plan-level section count by_construction | n 24 Wilcoxon, d 0.55: 0.81 / 0.36; MDE d 0.55 / 0.83 | passes |
| E03 | exact Wilcoxon of (rho - 0.9), songs 8 -> 24, one p = max over 5 parameters (IUT); permutation test secondary | per parameter 0.81 / 0.36 at d 0.55; IUT MDE d 0.74 / 1.03 | passes |
| E04 | primary on all 24 songs (shipped threshold); split kept for the calibrated-threshold secondary; cluster-t power sentence | MDE d 0.52 / 0.79; power at d 0.8 0.98 / 0.80 | passes |
| E06 | primary condition named: locks on, both principals pooled, n = 300 | critical 21 / 16; power at 0.05: 0.95 / 0.67 | passes |
| E08 | n 400 -> 1000; support `loss_count == 0` | 0 losses p 4.3e-5; power at 0.001: 1.00 / 0.92 | passes |
| E10 | per-song share unguarded minus random search, exact Wilcoxon, n 24 | 0.81 / 0.36 at d 0.55; MDE d 0.55 / 0.83 | passes |
| E11 | weight census; family, moves and p dropped | leaves the contrast set (m_round 18 -> 17) | passes (no longer a contrast) |
| E29 | primary = anytime AUC over evaluations 1-12; end-of-budget satisfaction secondary | 0.81 / 0.36 at d 0.55 | passes |
| E31 | album briefs 12 -> 24; diversity a secondary check on pitch-class/onset profiles | d 0.8: 0.98 / 0.78; MDE d 0.55 / 0.83 | passes |
| E32 | 2-fold cross-fit (24 test songs), 10 positives per song, 200 negatives | MDE d 0.52 / 0.79; conjunct passes 0.70 at 0.05 | passes |
| E50 | at least 25 codes stated (fewer: not_estimable); code-level t sentence | MDE d 0.51 / 0.77 | passes |
| E52 | exact binomial on 240 passages vs 0.90; `shipped` named; notes_only chord-following moved to secondaries | critical 224 / 229; power at 0.97: 1.00 / 0.94 | passes |
| E59 | H0 AUC <= 0.75 per generator, intersection-union (bootstrap) | AUC 0.9: 0.80 / 0.42; MDE AUC 0.90 / 0.92 | passes |
| E63 | margin 0.15; sealed briefs 12 -> 30 (R6-245: 30 briefs, 30 sidecars, 12 MGL songs = 72 files; R6-235 updated); one text-only attribute set, tempo hint excluded for P001-P040 | n 40 vs 30, SD 0.20: 0.93 / 0.64 | passes |

- Also edited so every contrast/reanalysis sentence names n and the test: E05 (n = 600 invalid items, 0.99 / 0.85 at
  0.02), E17, E43 (0.67 / 0.28 at d 0.8, family alpha 0.025), E58 (n = 183).
- No entry remains flagged. power_recheck.py reports flagged [] and ok = all 20 contrast and reanalysis entries.
- Round-level threshold: R6-002 freezes "at least six reasons newly backed (RP-175 expects about 6-8 non-trivial
  primaries to pass)"; the same text (r6_features.ROUND_THRESHOLD) appears in the plan, R6-002, R6-090, R6-242 and P6.
- Holm scenario simulation after the fixes (17 primaries, no trivial nulls): 12.19 expected rejections, P(at least 6)
  = 1.00. The scenarios use the effects assumed in the power sentences (d 0.55 or 0.8 where no source exists), so this
  is an upper reference, not a forecast; the frozen threshold stays at six as decided.
- validate_round6.py new rules: contrast/reanalysis power sentences name n (`n = <count>`) and the test, contrasts
  state one-sided alpha 0.05; census entries have no family, moves or p; the round-level threshold text is identical
  everywhere and present in the plan, R6-002, R6-090 and P6.
