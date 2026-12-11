# CLI paired rerun: first-sample rules (written before either list was drawn)

Written 2026-12-11 by a read-only research agent, before `sample-80-uniform.tsv` and `sample-80-failure.tsv` existed.
Input: `cell-inventory.tsv` in this folder, sha256 `5d2134bb60475363f1b283488417c90162f543ee6a80769c4f899f1d9bc45f49`
(3,086 cells). Change log: a first draw was made on inventory `bd83a5ef...`, whose bench `max_tokens` column read only
the cells' `stop_reasons` and so missed truncated requests that failed (`ok: false`, RR-4 1 of 1, T1b-L5 1, T1b-L6 1). The
column now also counts checkpoint answers with `stop_reason_raw` `max_tokens` per cell; the rule below is unchanged and
both lists were drawn again on the corrected inventory. The first draw is not used. Protocol: `../paired-rerun-protocol-v1.md` §7. Nothing was sent to any provider and no binary was run.

## 1. Eligible cells

- Every inventory row whose `prompt_source` is not `missing`. Missing: the 6 X38-MG375 fullsong runs and the 1
  X38-MG642 production run (their brief is built into the binary, not in a prompts file). 3,079 cells are eligible.
- The inventory already leaves out: holdout paths (never listed), mock or `real: false` rows, the reserve-build protocol
  tests (all mock), rc1 offline entries and fixtures, rows with 0 provider requests (X38 A4 derived rows, never-sent
  rows), preflight, dry, connect and key-test folders, the `evidence/` backup (a copy of `x38/`), seg1 copies,
  checkpoint replays and earlier attempts of the same cell (a rerun keeps its record attempt).

## 2. Strata

- Stratum = `line` x `arm`, written `line/arm` (for example `RR-1/claude-tools`). Settings inside a stratum may differ
  (R-2 effort high and low; RP031 claude-direct-mgl blocks A, D and var-a); they are not separate strata.
- `difficult` = 1 when `failed` = 1, or `loop_limit` > 0, or `max_tokens` > 0 (a cell with at least one result row
  whose stop_reason is `max_tokens`, the closeouts' truncation definition); else 0.

## 3. Allocation of 80 pairs (both samples use the same allocation)

1. For each stratum s with n_s eligible cells, q_s = 80 * sqrt(n_s) / (sum over all strata of sqrt(n)).
2. a_s = floor(q_s). The 80 - sum(a_s) remaining pairs go one each to the strata with the largest fractional part
   q_s - floor(q_s); ties by stratum name in ascending code-point order.
3. Cap: if a_s > n_s, set a_s = n_s and give the excess, one at a time, to the uncapped stratum with the largest
   fractional part (same tie rule), repeating until no stratum is over its size.
4. At least 1 per line: for each line in the inventory's line order with a total of 0, give 1 to its stratum with the
   largest n_s (ties by name), and take 1 from the stratum with the largest a_s among strata whose line total is at least
   2 (ties: smaller fractional part first, then name). Repeat until every line with an eligible cell has at least 1.

## 4. Uniform sample (`sample-80-uniform.tsv`)

- One generator `rng = random.Random(20261212)` (Python 3 `random`), created once.
- Strata are visited in ascending code-point order of the stratum name. In each, the eligible cells are sorted by
  `cell_key` (ascending code-point order) and `rng.sample(sorted_cells, a_s)` picks them; strata with a_s = 0 call
  nothing.

## 5. Failure-weighted sample (`sample-80-failure.tsv`)

- One generator `rng = random.Random(20261213)`, created once; strata in the same order, cells sorted the same way.
- Weighted sampling without replacement, a_s draws per stratum. Each draw:
  1. weight w_i = 3 if cell i is difficult, else 1, over the cells not yet drawn;
  2. u = rng.random() * sum(w_i);
  3. walk the remaining cells in `cell_key` order adding w_i, and take the first cell where the running sum exceeds u;
  4. remove that cell and repeat.
- This is the 3:1 weighting of protocol §7; when every cell of a stratum has the same weight it is a uniform draw.

## 6. Columns of both lists

The inventory columns, then `stratum`, `binary_status` (`matched` when a copy of the binary with the recorded sha256 was
found and its sha256 re-computed on disk, else `binary-unmatched`), `binary_location` (bin-root, reserve-build folder
or lane build folder; never run, only hashed) and `difficult`. Rows are in the order drawn.

## 7. Protocol v5 redraw (written before the v5 lists were drawn)

Protocol: `../paired-rerun-protocol-v5.md` §4. Same inventory (sha256 `5d2134bb...` above). Sections 1-6 describe the v1
draw, kept as `sample-80-uniform-v1.tsv` (sha256 `efb29bc275e3e6958b5f9866ef6f7449af304d9ae84a90b55de8023705d6d9a8`) and
`sample-80-failure-v1.tsv` (sha256 `69c5c7b0d1b818dbf2ee72b1754ac932435b9f99fb7d77c75ad85be4d110a43e`); they are not used.
The v5 lists are `sample-80-uniform.tsv` and `sample-80-failure.tsv`. Changes from sections 1-6, nothing else:

1. **Exclusions:** the strata `X38-MG286/local-llm` and `X38-MG286/local-llm-tools` (local Qwen, not the Claude API) are
   removed before allocation. The X38-MG286 Claude strata (`claude-direct-mgl`, `claude-tools`) stay. The X38 MG-375 and
   MG-642 rows stay out (prompt built into the binary).
2. **Allocation:** the section 3 rule, run on the remaining strata (80 pairs; the 4 pairs the local strata had are
   re-spread by the same square-root rule, so the X38-MG286 line keeps its pairs through its Claude strata).
3. **aisong strata** (every stratum whose arm starts with `aisong`): uniform draw in both samples. In the failure-enriched
   sample their weight is 1 for every cell (no 3:1); the section 5 draw procedure is unchanged otherwise.
4. **Seeds:** uniform `random.Random(20261214)`; failure-enriched `random.Random(20261215)`. Same stratum order, same
   `cell_key` sort, same procedures as sections 4 and 5.
5. **inclusion_probability** (failure-enriched file, one column per cell): the exact probability that the cell is drawn
   in its stratum under the weights used there. Weight-1 strata (or strata whose cells all share one weight): a_s / n_s.
   3:1 strata: computed exactly from the sequential draw of section 5 with the cells of each weight class exchangeable:
   P(not drawn) by recursion over (difficult left, easy left, draws left), each draw choosing the given cell with
   probability w / (3 * difficult left + easy left). The uniform file gets the same column, a_s / n_s.
6. **Loop-ablation subset** (`ablation-subset.tsv`), drawn from the v5 uniform sample only, `rng = random.Random(20261216)`:
   - success = `status` ok, failure = `status` not ok;
   - for the failures, then for the successes: group the class's sampled cells by line; sort the line names
     (code-point order) and `rng.shuffle` that list; then go round the shuffled lines, each round taking from every line
     that still has cells one cell chosen by `rng.choice` over its remaining cells sorted by `cell_key`, until 6 cells are
     taken or the class is used up;
   - 6 failures and 6 successes (12 cells), at most one per line until every line of the class has given one.

## 8. Offline extraction (`offline-extract.tsv`)

For every cell in either v5 sample, read only from the archived records (no call, no binary run):
- `last_validated_draft`: bench cells, the kept plan `mgl/<arm>_<prompt>_<seed>.mgl` in the cell's folder with its
  sha256 (recomputed; checked against the cell's `mgl_sha256`); aisong cells, the committed revision id with its
  `score_hash`, else the validated plan hash (`plan.provenance.mglHash`); `none` when no draft validated.
- `first_divergence`: the first validation error or refused proposal, as `request <n>: <class>`; sources named per row.
- `failure_stage`: plan, first commit, validation, export, cap or none. Mapping: ok cell = none; bench error `bench.real.invalid_plan` or an `mgl.*`/`lint.*` class, or an aisong plan `refused` = validation; `tool.loop_limit`, a provider failure such as `response.truncated`, or an aisong plan `provider_failed` = plan; a cap, budget, credit or spend refusal or halt = cap; an aisong plan proposed but not committed = first commit; committed but no kept song = export. In the v5 samples only none, plan and validation occur.
- Where the records lack data: the validator message of a request that was followed by a repair turn is not archived (the answer text is, in the checkpoint), so such rows say "class not archived"; claude-tools tool results (and any check_draft errors inside the loop) are not archived; aisong role-level request indexes are not archived; R2-A-high-n6 has no checkpoint. Provider-side events (truncation, tool-loop failures) go in `other_first_event`, not in `first_divergence`.
