# Merge log: experiments inventory draft into `paper/experiments.md`

Research, 2026-12-09 (EST). Under the consolidation map
([consolidation-map-addendum.md](consolidation-map-addendum.md) row `experiments-inventory-draft.md`;
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) section 6.2), the draft
[experiments-inventory-draft.md](experiments-inventory-draft.md) became the body of
[../paper/experiments.md](../paper/experiments.md). The draft is kept, unchanged. Only `paper/experiments.md` and this
log were edited. No commit, build or test was run. No folder under `out/` and no holdout or private results path was
opened. No RC1 outcome is stated or predicted.

## 1. Method

- `paper/experiments.md` existed (X1-X7, 2026-12-03), so the draft was merged into it, not written beside it.
- Draft sections 1-6 became sections 2-8 of the file, renumbered. Draft section 7 (proposed changes) became section 9
  (changes made).
- The X1-X7 narrative of the old file is kept in full as section 4.7, in X1-X8 order. Reason: the metric registry,
  `tests/core_standalone/r6_metric_validity_check.cpp` and several specs cite "docs/lab/paper/experiments.md X6". The
  X6 heading and table are unchanged.
- Links were re-pointed from `research-review-audit/` to `paper/`. Every relative link was checked to exist.

## 2. Discrepancies applied (experiments-discrepancies.md)

| # | Fix | Where in the file |
|---|---|---|
| 1 | X4: "Every edit in every class is the same velocity change" replaced by the code-based text (random non-zero delta -20..+20 per case for control, stale and locked; invalid edits inject one of 10 faults, no velocity change) | 4.7 X4 intro; 4.4 X4 bullet kept from the draft |
| 2a | X2: B12 asked for the default; 5 of 23 non-default genre names recognised | 4.7 X2 post hoc bullet; 4.4 |
| 2b | X5: 22 of 24 generated projects, 2,505 of 57,529 events (4.4%), 24-302 per piece | 4.7 X5 new sub-bullet; 4.4 (its "line 94" pointer now reads "section 4.7, X5") |
| 3 | `exp/briefs.json` line endings: committed blob matches the manifest; reader note | 4.1 note (draft text) |
| 4 | Banned word removed everywhere, negated uses included. Class cell now "Exploratory and descriptive (this paper; fixed in an internal plan before the run; offline)". The old section 4 heading is gone (provider observations are now pointers, section 7) | 1; 7 |

Draft section 7 items 6-8 also applied: X4 moved back between X3 and X5; provider observations and prior-protocol rows
became pointers (technical-report.md sections 6.9 and 6.11, baseline.md sections 4.2 and 4.3); "Blocked arms" became
a not-run list with RQ18 updated (album layer exists; E31 and E32 part 1 test it).

## 3. Tonight's facts added

| Fact | Source | Where |
|---|---|---|
| Offline start condition and order: 35 non-quiet entries in frozen.json matrix order beside the paid MIDI lane, starting with supplement block R-1; E26 last among them; E06, E29, E41, E46, E49 after them in one quiet window; bin-root and X38 manifest checks first; disclosure line | [rc1-disclosure-register.md](rc1-disclosure-register.md) last sections (the "later the same evening" ruling supersedes "after the paid runs"); `v2/rp031-stage1-commands.md` hand-over record | 5.4; E26 cell of 5.1 |
| RC1 exploratory supplement: protocol at 943095e2f, blob sha256 0802454d...4205 (re-hashed here, matches item 36 and the stage 1 record); ranks R-1..R-6 plus 50 reserve, 358.20 planned; cap S0+R0 at most 499.00; hand-over order with M0-M5; time stops; empty outcome table | [rc1-supplement-spend-plan.md](rc1-supplement-spend-plan.md) at 943095e2f (unchanged since); deviation item 36 | 6.5 |
| MIDI lane reallocation and the unfrozen reserve build, not evidence; no counts listed | Deviation item 37; rc1-disclosure-register.md last section | 1 (class row); 6.6 |
| E43 and E63 registered not_run (OD-R8-1); p = 1 kept in family and m = 17; status cell filled, all other fields empty | rc1-fill-fixes.md wording; rev11-fill-sheets.md | 5.1 cells; 5.3 status cells; 5.5 |

Note: deviation items 32-37 are on main (last at 6deba9dcf). This branch's copy of `paper/deviations.md` still ends at
item 31. The file says so in section 9 item 7. The links resolve to the same file; the items appear once main is
merged.

## 4. Registration hash check

The 42 per-entry sha256 in section 5.1 are copied from the draft unchanged.

Spot check (5 entries drawn with `shuf -n 5` over the draft's 42 rows) against the REG index of
`docs/lab/round6/experiments-r6.md` (read only; unchanged against HEAD; file sha256 b3db5f17...deba in this worktree):

| Entry | Draft / file sha256 | REG index line | Match |
|---|---|---|---|
| E04 | 3fb19d7d05c2368910b839c700b7c6219e3db636d5f58e5d13735352bae992bf | 34 | yes |
| E05 | 3f5b21d23a2753400a729cef5b13a080b3b16cfa0539f7111d9c97166df6a635 | 35 | yes |
| E09 | d570c5044c8182fb4dee4d935a769d1d780f9537d475fa36eda2a5743a07aa82 | 39 | yes |
| E11 | ca4a2b6a352d64786d34e374a5a828f469bc14db79b690309072245927b86fb1 | 41 | yes |
| E32 | f6124d8e94f0c3a6060eba1d1850085d1fdfbb2033e629604cbca6957b239119 | 49 | yes |

Full check: all 42 (entry, sha256) pairs of the draft were also compared with the 42 index rows of REG. All 42 match.

## 5. Not changed

- Every X1-X8 number, interval and p value. No number was recomputed.
- The draft, the discrepancies file, `round6/experiments-r6.md`, `deviations.md` and the manuscript.
- Manuscript line 1985 still repeats the wrong X4 wording; that is for the manuscript owner (discrepancy item 1).
