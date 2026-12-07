# Research: MG-909

## D1 Studio contract of the statistics helpers
- Decision: use the MG-899/MG-900 contracts as fixed on feat/mg-898-902-stats-parity-1
  (specs/899.../contracts/stats-paired.md, data-model.md; specs/900.../contracts/stats-proportion.md): input through
  `--data FILE` (a JSON object with the params fields), result `mg.stats.paired/1` with `method`, `p_greater`,
  `p_less`, `hl`, `mde`, `tost`; proportion result per the contract.
- Rationale: the predecessors' plans and captures are fixed (schedule rule 2, pipelined Spec Kit); implementation
  waits for them on main.
- Alternatives: inline `--params` (rejected: command length grows with the input).

## D2 Mapping to the old copies
- `one_sided(ctx, d)` = (r.p_greater, r.p_less, r.method) with test wilcoxon (zero_method default wilcox) or sign
  (default drop) by `ctx.fallback_active`.
- `shift(d)` = {estimate, interval, method, zeros} of r.hl (hl true, registered resamples and seed).
- `mde_at(n)` = (r.mde.value, None) when reached, else (r.mde.bound, note); the note text differs between the e02 and
  e43 copies, so only presence is compared (spec assumption).
- `tost_row(field, family, d)` = {field, family, n: len(d), estimate, interval90, equivalent, outcome, raw: r.tost}.
  The old row's `n` is `len(d)`; the view uses `r.tost.n`, which the capture shows equals the pairs count; the test
  checks the equality on every fixture.
- e03's `mde_at` (family power to the fifth) is entry-specific and stays in E03's migration.

## D3 Recording placement
- Decision: inside `Context.studio`, after the attempt line is appended, so seq and call number are known and the
  existing record is untouched. Files `recorded/call-NNNN.json` (stdout bytes, empty on timeout), listing
  `recorded/index.jsonl` appended line by line (canonical JSON, sorted keys). Run id = the songs run folder name.
- Rationale: one studio path, nothing to switch; the listing exists during the run so the analysis can read
  recorded files before the manifest is written.

## D4 Baseline for "the same calls as today"
- Decision: `mg_evidence equiv run --entry E35 --old-rev <pinned> --inputs dev --bin <slot Release> --seeds 7` with
  the dry run; verdict identical; then compare the `call` lines of WORK/old/run/attempts.jsonl and
  WORK/new/run/attempts.jsonl. The pinned revision is the main commit merged last before the runner edit.
- Alternatives: re-implementing the old Context in the test (rejected: not today's path).

## D5 Planted entry
- Decision: the MG-666 planted root (tests/r6/runner/plant.py) with E93's analysis replaced by tests/r6/r7/planted_e93.py
  and the root re-frozen; dry run with `--dev-bin` and seed 7. It calls `S("info", ...)`, `paired_test`,
  `proportion_test`, `write`, and reads back its own recorded files through `ctx.recorded`; the refusal cases are
  planted afterwards on copies of the run folder (unlisted file, edited file, listing line from another run, deleted
  file, deleted listing) and read with `read_recorded`.

## D6 Condition 9 keys
- Decision: tests/r6/r7/keys.txt lists each key the helpers, views and reader read (envelope `ok`, `result`, `error`,
  `code`; paired and proportion fields). The test checks each against the MG-899/900 real captures and the planted
  run's recorded files (real studio output); a key in no real file fails.

## D7 Bundle placement of recorded files

- Decision (reversible lead decision, after the first full suite): files under a `recorded/` folder go to the bundle's
  environment part whole (raw kept, like `run.log` and `journal.jsonl`), and the manifest block is named
  `recorded_inputs` and listed in the bundle's volatile keys.
- Rationale: every studio envelope carries a time-based `revision` id, so the recorded bytes, their sha256 values in
  the listing and the listing's sha256 in the manifest differ between two runs of the same entry. Kept in the content
  part they broke the content-root equality the journal, reproduce, cleanroom and bundle tests rely on. The plain key
  `recorded` is not made volatile because studio.py and citations.py use it for other data.
- Alternatives rejected: stripping `revision` from the recorded bytes (row O10 needs the stdout bytes unchanged);
  canonicalising the envelopes in the content part (the listing hashes would still differ).
- Consequence: the C++ bundle port (MG-910) must mirror the `recorded/` environment rule and the volatile key.
