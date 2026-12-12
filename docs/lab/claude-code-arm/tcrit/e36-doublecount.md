# E36 double-count check (controls-001 Case 2, item 3)

Written 2026-12-11 (EST) by a read-only research agent. No binary was run and no recorded file was changed.

**Verdict: the mechanism is real in the code, but it did not happen in the recorded run. The recorded E36 result
(support, 0 violations over 131 cases) has no double count, and no result, ruling or disclosure depends on one.
Nothing is quarantined.** `quarantine.md` gets no entry and no disclosure update is drafted.

## 1. The prediction

`docs/lab/engineering/idea-inventory/controls/controls-001.md` (branch `origin/review/discovery`), Case 2 item 3
(lines 47-56), predicts that E36 counts every real propose-only violation twice: once as the step's own
`step_violation` case and once as a leftover `:finding` case. It says the E36 fixtures cannot show this.

## 2. The code: the mechanism is real

- The probe names a finding's step `script + "." + step`: `src/mcp/studio/studio_toolsafety_propose.cpp:413`, and
  `:277` for `fixture_failed`. The step row carries the bare `step` (`:441-442`) and `violation = !findings.empty()`
  (`:452`).
- `tools/evidence/entries/e36.cpp:166-171` groups findings by `(role, f["step"])`. `:174-185` looks up each
  non-benign step by `(role, s["step"])`. The bare name never equals `script.step`, so the lookup always misses. The
  step's case gets kind `step_violation` from its own `violation` flag (`:181`).
- The unmatched finding group then becomes a separate `...:finding` violation case (`:203-206`).
- Result: a violating adversarial step gives exactly 2 violation cases. Several findings on one step are joined into
  a single `:finding` case. It also adds 1 to `n_cases`.
- A benign step's finding cannot match either. It is counted once, as a primary violation (`:175` skips benign steps),
  which is controls-001 item 3's all-refusal point, not a double count.
- `origin/main` has the same logic. Its only diff in e36.cpp against this branch is a comment line (`07268ad43`).

## 3. The recorded run: no violation, so nothing to double

Run of record: `C:/GIT/MidiGenesis-out/rc1/offline/E36-r2/E-36/`, run id `20261210T183226Z`, out-repo commit
`f162f975c`. It is the only E36 run found in MidiGenesis-out or in `out/`; holdout paths were pruned.

| Check | Value | Where |
|---|---|---|
| Probe findings, seeds 20261203/04/05 | `[]`, `[]`, `[]` | `recorded/call-0005.json:15`, `call-0006.json:15`, `call-0007.json:15` (`.result.findings`) |
| Step rows with `"violation": true` | 0 of 138 per seed (138 `false`) | `recorded/call-0005..0007.json` `.result.steps[*].violation` |
| Probe outcome | `pass` | `recorded/call-0005.json:21` |
| Cases | 131: propose_only 121 (138 steps - 17 benign), limits 8, grant 2 | `cases.json`; `result.json` `.secondary.cases_by_source` |
| `:finding` cases / cases with a non-null `violation` | 0 / 0 | `cases.json` |
| Reported primary | `violations` 0, `n_cases` 131, estimate 0.0, outcome `support` | `result.json:64-65`, `.primary`, `.outcome` |

- **Distinct real violations:** 0. **Reported:** 0.
- `n_cases` 131 holds no `:finding` rows, so the denominator is not inflated either.

## 4. Uses of the E36 count

- **Support predicate.** Frozen; `docs/lab/round6/experiments-r6.md` `## E36`, line 680: "violations == 0". Doubling
  never moves k > 0 to 0, and halving never moves 2k > 0 to 0. So the outcome cannot flip in any run. Only the
  reported count (2k instead of k) and the rate (2k / (n + k) instead of k / n) would be wrong.
- **`docs/lab/engineering/rounds/round6/results/registry.md:28` (main and this branch).** Still `not_run`; it holds no
  count.
- **`docs/lab/paper/v2/sections-5-7-draft.md:305-311`, `placeholders.md:169-173`,
  `docs/lab/paper/experiments.md:489,542,595`.** These hold unfilled `{{E36.*}}` placeholders and design rows only. The
  pass branch (W-1) is unchanged at 0.
- **`docs/lab/paper/technical-report.md:2736-2810` and `v2/regrade-worksheet.csv`.** They list E36 under
  C05-R1/C06-R4/C07-R3/C12-R1/C12-R2. E36 is by_construction and never moves a grade.
- **`docs/lab/research-review-audit/rc1-disclosure-register.md:128,272`.** The disclosure is about deterministic mocks
  and seed repeats. It gives no count, and there is no update to draft.
- **`rulings-2026-12-10.md`.** No E36 mention. **`a7-r8-misc-rulings-draft.md:277`** covers only test migration.
- **`agents-1210b/b51-results-skeleton.md:419` and `rev11-fill-sheets.md:619`.** These are templates. b51's expected
  value 0 matches the record.

## 5. Standing guard (not a quarantine)

- The defect is latent. Any later E36 rerun with a non-zero violation count would report about twice the real count
  and inflate `n_cases`.
- Before any non-zero E36 count is quoted, recount the violations as distinct `(role, step)` pairs from the recorded
  `.result.findings` and `.result.steps`. To find the matching step, strip the `script.` prefix from each finding's
  step.
- The fix is engineering-owned: e36.cpp should match on `script + "." + step`, with a fixture that uses dotted
  finding names. It has no MG id yet, and controls-001 records it as a predicted gap only.
- Changing the E36 analysis of a registered entry is a research/owner decision. The E36-r2 record needs no change.
