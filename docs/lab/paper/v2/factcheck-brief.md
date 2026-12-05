# Paper v2 fact-check brief (RP-184; run after sections 5-7 are filled, before the red team answers are merged)

Check every number and every outcome statement in the filled Paper v2 sections 5-7 against the Round 6 evidence pack.
You are a verifier, not an editor: report, do not fix. Two agents run the same brief independently (A and B); the
lead compares their reports.

## Inputs

- Filled `docs/lab/paper/v2/sections-5-7-draft.md` and the unfilled version at the RP-184 commit (to know which
  spans were placeholders: `git show <RP-184 commit>:docs/lab/paper/v2/sections-5-7-draft.md`).
- `docs/lab/paper/v2/placeholders.md` (token to schema field and producer).
- The evidence pack under `docs/lab/engineering/rounds/round6/`: `evidence-release/release-manifest.json`,
  `family-table.json`, `claim-table.md`/`.json`, `tables/`, `evidence-build.json`, the R6-243 reproduce report
  (`.autonomy/evidence/<MG>/reproduce-report.json` on main) and `results/E-NN/{result.md,manifest.json,deviations.md}`.
- The filled `docs/lab/paper/v2/regrade-worksheet.csv` and `deviation-log.md`.

## Method

1. Diff the unfilled and filled draft. Every span that replaced a placeholder is a check item: look up the token's
   field in the named source and compare. Equal means the same value with the same rounding rule the pack's tables
   use; a reformatted value (for example one printed with fewer digits) is equal only when it matches the
   pack's printed table.
2. Every number in the filled text that did not come from a placeholder is a check item too: it must be a frozen
   constant (a threshold, alpha, member count, seed) found in `experiments-r6.md` or `decision-rules.md`, or a round 2
   grade count from claim-strength.md. Anything else is `unsourced`.
3. For each entry, the kept branch must match: outcome (support, null, contrary, not_estimable, not_run), the
   predicate on the Holm-adjusted p, the claim-table status, fallback use (deviations.md), the E39 label and the E26
   identity for the entry. A branch that does not match the pack is `wrong_branch`.
4. For each claim and family reason in section 6, recompute the grade from the filled worksheet with
   `decision-rules.md` (G-1, G-2, C-1) and compare. A mismatch without a deviation row is `wrong_grade`.
5. Confirm the reproduce outcome is `reproduced`; if it is `differs`, every number downstream of the first difference
   is `unverified`.

## Output

`docs/lab/paper/v2/factcheck/report-<A|B>.json` (create the folder; commit nothing): one item per check with
`{"span": "<text>", "location": "<section/line>", "token": "<placeholder or null>", "source": "<file:field>",
"pack_value": "...", "paper_value": "...", "verdict": "equal|differs|unsourced|wrong_branch|wrong_grade|unverified"}`,
then totals per verdict. Pass: zero items other than `equal` in both reports.

## After the fact check (lead)

Differences are corrected to the pack value (the pack is the source) and the rules are re-applied (decision-rules.md
C-4); a correction that changes a kept branch or a grade is re-checked by one more run of this brief.

## Forbidden

No edits to the paper, the pack or the rules; no recomputation of statistics from raw data (compare with the pack
only); no provider calls; quote at most 15 words of any source.
