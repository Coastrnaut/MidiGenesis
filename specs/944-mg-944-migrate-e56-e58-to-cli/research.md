# Research: E56 and E58 migration (MG-944)

Base: M1 D1-D9; MG-942 R1, R8, R12; MG-943 S5 (`inputs_read`). Each decision is a reversible lead decision of 2026-12-07.

## U1. Corpus through MG-913

- Decision: record `studio corpus census --root R` and `studio corpus read --root R --kind cell` first (declared calls,
  D3). The plan stage reads the census's missing-source list (absent -> old not_estimable result and check line) and the
  cell records in their read order (equal to corpus.py `iter_records("cell")`, MG-913 acceptance 5).

## U2. Key verdicts by the MG-923 rule

- Decision: `real.key = key_met(realised_key.key, attrs)`, `decl.key = key_met(declared_key, attrs)` with MG-923's core
  rule in process (same rule as corpus.key_met, MG-923 FR-003); tempo and metre from `plan_vs_brief.<f>.pass is True`
  when stated. No `lab attributes` call per cell (the O10 call plan is unchanged), as M1 decided for E02.

## U3. Temp folder, briefs and the SMF hash

- Decision: the step list creates the temp folder (prefix e56-/e58-) and names outputs `NNNNN.mid` by the count of
  entries already in it, writes E56's brief file `brief-<prompt>.json` right before each realisation from the plan
  stage's `brief_text` (the old `json.dumps(corpus.brief_targets(a))` bytes, produced by e56.cpp with Python's default
  separators and insertion order), and removes the folder at the end. The analysis takes "written" and the SMF sha256
  from the snapshot result (`written`, `sha256`: src/cli/studio_core.cpp:327-331), equal to `out.is_file()` and the
  file hash of the old code.

## U4. Exclusion rules

- Decision: per recorded call, the old rules: E56 realise_and_score (code None, 1, or nonzero without envelope ->
  excluded "timeout"/"crash exit N"; other nonzero or not written -> refused), adherence likewise; A4 critique-loop
  crash rule; E58 realise ("excluded:timeout", "excluded:exit N", "refused:exit N", "observed"); metrics/adherence
  nonzero -> empty values / null share. Exclusions are returned in call order after the mismatch exclusions.

## U5. Statistics and rounding

- Decision: E56 pairing uses `xstats::hodgesLehmann(d)` with its defaults (resamples and seed as stats.py
  hodges_lehmann) and `mean`; `round(x, 6)` via pyRound6; E58 variance shares with the same rounding, total with
  9-place Python rounding (a pyRound(x, 9) helper in the stats port if present, else a Python-compatible decimal rounding
  in the shared entry utilities, tested on boundary values). No other statistic.

## U6. Keys read (condition 9/10)

| call | key | class | emitter |
|---|---|---|---|
| snapshot | result.output.sha256, result.output.written | required on the --out path | src/cli/studio_core.cpp:327-331 (the object the snapshot result carries as `output`; checked on the real D run 2026-12-07) |
| adherence (E56, with --brief) | result.plan_vs_brief.tempo/metre.pass | required on the --brief path | src/analysis/brief_adherence.cpp:687-690 |
| | result.realised_key.key | required | brief_adherence.cpp:735 |
| | result.declared_key | required | brief_adherence.cpp:740 |
| adherence (E58) | result.score_vs_plan.<field>.pass | required object; pass may be null (old filter kept) | brief_adherence.cpp:813 |
| metrics | result.values | required (old `or {}` default listed and kept if the emitter can omit it; cited at implementation) | cited at implementation |
| lab critique-loop --mode a1 | result.refinement.initial, final, improvement, accepted | refinement required on the a1 path (src/evolution/lab_commands.cpp:509); inner keys from searchRunJson (cited at implementation) | |
| corpus census/read | as MG-913's contract | required | MG-913 |

## U7. Inputs

- Decision: P = the old tests' synthetic corpora (E56 30 prompts; E58 3 prompts) over dev plans, built as planted roots
  with the real attribute sidecar; all fields compared. I = the real recorded MG-286 corpus, compared only on recorded
  calls, realised SMF hashes, per-cell statuses and verdict rows; the comparator is told to skip result.json, arms.json,
  x8.json, variance.json and every other statistic-bearing file on I runs, and the report states that no outcome was
  computed into any summary. Never `--bin-root`, never the holdout.

## U8. Oracle and old tests

- Decision: oracle = merge-base before each rewrite; the old tests change only their `ANALYSIS =` path to the export.

## U9. Analyze fixes

- FR-005 gets an explicit call-plan assertion (T010): every recorded call is an offline command, no provider.
- Key-presence captures (condition 9) are committed only from D runs on dev plans; captures from the real MG-286 corpus
  (I) are checked in place under out/ and only their hashes are committed (T020).
- Source: /speckit-analyze findings F1, F2 (MG-944).
