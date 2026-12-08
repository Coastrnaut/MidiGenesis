# Research: E42 and E47 migration (MG-941)

The shared M1 design D1-D9 and the M4 decisions W1-W9 (specs/940-mg-940-migrate-e51-e48-e49-to-cli/research.md,
especially W7-W9) apply. Decisions X1-X6 are MG-941 specifics, reversible lead decisions of 2026-12-07.

## X1. E42 plan fields in process

- Decision: the step list makes the old `song create` calls and lists each written `plan.mgl` (path, sha256) beside the
  call in steps.json; the analysis reads the listed plans and the recorded envelopes' `result.genre.used` and
  `result.genre.fallback_announced`, and calls mg_core `planFields` and `compare` (MG-928) for each pair with the probe
  defaults, the paraphrase's targets and text from the frozen set (read from the root with the manifest check).
- Rationale: these are the functions `studio validity plan-fields` wraps, parity-tested against validity.py in MG-928;
  in process keeps O10's call list unchanged (no 265 added calls) and the analysis a pure function of listed files.
- Alternatives: one declared `validity plan-fields` call per pair (rejected: adds calls and recordings for no change in
  output; still mapped in the path-map row).

## X2. E42 set check and LF read

- Decision: the analysis performs `set_problems` (manifest `files` sha256 over the LF-normalised bytes, `read_lf`
  semantics; missing briefs) itself, reading the set from the root; the result is the old not_estimable record. The
  brief JSON files the step list writes (`{"schema": "mg.composer.brief/1", "prompt": text}`, json.dumps default
  separators, no trailing newline) stay in Python because they are argv inputs.

## X3. E42 bootstrap and rounding

- Decision: `rate()` maps to mg_core `clusterBootstrapCi(clusters, mean, RESAMPLES, 20261203)` over non-empty clusters
  in BRIEFS order, with the estimate and interval rounded with Python `round(x, 6)` semantics (round-half-even on the
  binary value; the C++ uses the repr-based rounding helper in pyjson or ports CPython's `round` for doubles). The
  weakest class uses Python's stable `sorted` by rate (ties keep the alphabetical class order).

## X4. E42 planted replies (class P)

- Decision: as the spec Clarifications: the old test's `plan_text` replies are generated once into a fixture folder
  (pinned sha256) and served to the old side by a context shim and to the new side as a planted run folder with a
  listing of the same run id. The registered briefs are used only for class I (both sides' parse records compared, no
  rate). Research checks this P use at merge.

## X5. E47 statistics and raw table

- Decision: per-song differences in SONGS order; Wilcoxon `p_greater` or sign test under `context.fallback_active`;
  `hodgesLehmann(diffs, RESAMPLES, BOOT_SEED)`; the MDE formula with the two z constants verbatim and the unit text with
  `{d:.3f}` and `{sd:.4f}`; `test_detail` drops keys matching `p|p_\w+|\w+_p` (fullmatch); Wilson for rates; exact
  binomial `p_greater` with NaN written as null; raw.json via the C13 writer (`json.dumps(indent=1, sort_keys=True,
  allow_nan=False)` plus LF, `preregistered` = RAW_LEVELS_HL). `wilcoxon_mde` needs the sample SD with n - 1.
- `clean()` applies to the whole result (NaN to null).

## X6. E47 plan text mention of critique-set

- Finding: round7-plan.md's MG-941 scope says "Statements from `studio validity critique-set`" for E47, but
  scripts/experiments/e47/analysis.py reads no critique statements (it calls only `critique counterfactual`); the
  critique-set command belongs to E48's inputs (MG-940). Decision: no critique-set call in E47 (O10 forbids adding
  one); the e47 report notes the plan wording.

## Required versus optional keys (condition 10, preliminary)

- E47 `critique counterfactual`: `mapping_sha256`, `pairs` required (src/cli/studio_critique_counterfactual.cpp:82
  output schema `required`); per pair `status` required, `reason` optional (only on unscored pairs; old default
  `unknown`), `arms` optional per old `.get("arms") or {}` (to be cited from the pair writer); arm `status`,
  `mentioned`, `baseline`, `persisted`, `points_away` to be cited from the arm writer; `error.code` optional (old
  default `exit N`).
- E42 `song create`: `result.genre` with `used` and `fallback_announced` required on success
  (src/cli/studio_song.cpp:526 and its schema line 719); `result.provider.is_mock` optional (written only for mock and
  replay providers, src/cli/studio_song.cpp:363; old default False through `is True`).
- The implementing agent confirms every line at the merge-base and fills each report's census.
