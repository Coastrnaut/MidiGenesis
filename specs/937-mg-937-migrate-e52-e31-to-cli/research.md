# Research: E52 and E31 migration (MG-937)

Shared design D1-D9 (group M1) and MG-935 R1 (in-process mg_core code) apply. Reversible lead decisions of 2026-12-07.

## R1. E52 batch key call (O10 reading)

- Decision: one `studio theory key --batch --inputs LIST --estimator kk|temperley` call per product estimator name in
  ESTIMATORS order with that estimator's mode, profile and bass weight; LIST is a listed steps file `steps/key-inputs.json` = `{"inputs": [{id, file}]}` in old passage order (files relative
  to the list). The batch envelope is ok with one row per input; a row's `exit` is the in-process single call's exit.
  The call map in the report pairs each old `theory key --input P OPTS` call with row P of the batch call.
  Excluded passages: a row with a non-zero exit gives `P|NAME` excluded "crash exit N"; a batch call that crashes or
  times out gives every passage of that estimator excluded with "crash exit N" or "timeout".
- `as`: the batch call is refused (`key.unknown_option`, exit 2); the analysis records `refused[notes_only_as]` and
  inserts the refusal coverage line at the point the old loop would (first passage, after that passage's earlier
  estimators' exclusions), so coverage order is unchanged.
- Proof: a test runs, on development passages, each single call and the batch call and compares key, tied, tied keys.
- Alternative rejected: keeping per-passage calls (5 x N processes; MG-928 exists for this).

## R2. Passage sources and the frozen group check

- Decision: SPLIT dev: the step list lists the committed dev files (`key-*`, `contra-*`) as steps data with sha256
  and no group check (as today). SPLIT test: the step list runs `theory fixtures generate --split test --out WORK`
  (declared call, replaces `validity.make_item`); the passages step groups the generated files by the generator's
  group field and compares each group's set hash with the frozen manifest; a difference is written to steps.json
  `context.problem` and the analysis returns the old not_estimable record.
  In the slot the test split is regenerated and hash-checked only (class I): the fixtures call and the passages step,
  never `entry analyze`.
- The step list reads effective constants (SPLIT, LIMIT) from `entry describe --entry E52 --json [--test-overrides]`.
- Passage selection (`passages`, LIMIT per (class, length)) happens in the analysis; the step list estimates every
  listed passage the analysis names in `entry step --entry E52 --step passages` (writes steps/passages.json: id, source
  file, notes file, in old order), so LIMIT has one source.

## R3. Reference estimates (I2)

- Decision: the step list imports theory_reference.py from scripts/experiments/theory_reference/ as today and
  writes per passage `{key, tied_keys}` or `{refused: message}` into steps.json; the analysis converts with the old
  `as_key`. theory_reference files are untouched; a test compares their sha256 with the frozen values.

## R4. Exact binomial tail and MDE

- Decision: `upper_tail` ported literally: `lgamma` as CPython 3.12's own `m_lgamma` (Lanczos, mathmodule.c), `log`,
  `log1p`, `exp` from the CRT (the python.org Windows build uses the same MSVC CRT), the sum as `pySum` (CPython 3.12
  Neumaier `sum()`), `min(1.0, ...)`; `mde_binomial` as the old 60-step bisection. G7a `binomialMde`/`binomialExact`
  are used only if a test shows byte equality with the old local functions on n in 1..600; otherwise the local port.
- Check: p_raw and mde byte-identical on D and P.

## R5. Kappa with the variant-cluster bootstrap

- Decision: each (a, b) key pair is encoded as a double (key code tonic*2+mode, null -1; pair code (ca+1)*64+(cb+1), non-negative and decodable) so the
  G7a `clusterBootstrapCi` (vector of double clusters) draws the same indices; the statistic decodes and applies the
  old local kappa (categories as a set, `po`, `pe` loops in the old order, `1.0 if pe == 1`). Output dict as stats.py
  `cluster_bootstrap_ci(effect="cohen_kappa")`.

## R6. Per-passage file and JSON layout

- Decision: per-passage.jsonl lines as `json.dumps(sort_keys=True)` (default separators, no indent), tuples as lists;
  result.json through the M1 writer with the old `clean` (NaN -> null).

## R7. E31 briefs step

- Decision: `entry step --entry E31 --step briefs --run DIR --root DIR` derives the briefs exactly as `album_briefs`
  (song window, `song_fields` regex semantics: `^KEY\s+([A-G][#b]?)_(MAJOR|MINOR)\s*$` multiline, `^TEMPO\s+(\d+)`,
  defaults C major / 120) and `without_bible`; writes steps/briefs.json and per brief `ID-A.json` (`{schema, album,
  plans}`), `ID-B.json`, `ID-C.json` with Python `json.dumps` default layout (", ", ": ", ensure_ascii, insertion
  order), plus `base.mgl`, all listed with sha256. The step list copies them to the old temp names.

## R8. E31 statistics and raw table

- Decision: album means by `stats.mean`; paired: sign test under the fallback else exact Wilcoxon, `p_greater`;
  Hodges-Lehmann with its percentile bootstrap; MDE by `mde(power_wilcoxon)` hi 5.0; raw table by the M1 port of
  `raw_arm_rows`/`write_raw_table` (D4 note). Arm records (status, outcome, evaluations, relations_pass, duplicate
  flags, order percentile, links) are rebuilt from the recorded envelopes exactly as `arm_a`/`arm_bc`/`links`.

## R9. Overrides

- E52: SPLIT, LIMIT, PRIMARY_BARS, RESAMPLES, FOLLOW_BAR (the old bounded test's edits). E31: ALBUMS, SEEDS_USED.
  Anything else `entry.refused.not_overridable`; registered mode `entry.refused.overrides_registered`.

## R10. Equivalence inputs

- E52 D: the committed dev split (tests/r6/theory/fixtures/dev) bounded as the old test (SPLIT dev, LIMIT 2, PRIMARY_BARS
  4, RESAMPLES 200, FOLLOW_BAR 0.90); P: catalog without `theory key`, a differing fixture group (planted manifest on a
  planted root with a small plan), a crashed estimator row, a reference refusal. Oracle: the exported old script with
  the old line replacements.
- E31 S: synthetic songs from the old test's generator at the main-set path of a planted root (never the R6-004
  songs), ALBUMS 1, SEEDS_USED 1; P: no auto album, no link command, a crash, a refusal.

## R11. Proposals to research

- O10 reading for the batch key call (R1); path-map rows in the reports (experiments-path-map.md is research-owned).

## Implementation revision (2026-12-07)

R1 (batch key call), the `entry step` decisions (passages, briefs) and the per-run temp-folder placeholder of T018 are
superseded: the step lists prepare inputs and keep the old per-passage and per-arm calls in the old order (see
plan.md, Implementation revision). The runner's `short()` already records only the file name of a path outside the
root, so E31's temp folders need no placeholder (old and new argv equal). Kappa pair code as implemented:
(a+1)*100000+(b+1) over tonic*64+mode codes, categories in sorted code order (the old set order does not change the
value: P and S identical). Overrides: E52 adds BAR_P0 (test only, the old support case lowers it); a fixed constant is
`entry.validation.override_fixed`. Strict readers: a recorded exit-0 envelope missing a required key fails with exit
5 naming key and recorded file (old code would have used a silent default; declared difference, planted input only);
a refused recorded read is a technical failure and an exclusion `recorded input <reason>`; `recorded.no_manifest` and
`other_run` refuse the run (exit 7).
