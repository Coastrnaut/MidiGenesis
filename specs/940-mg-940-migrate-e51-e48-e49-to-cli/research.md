# Research: E51, E48 and E49 migration (MG-940)

The shared M1 design D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md) applies unchanged: the `mg_evidence entry
describe|analyze` command in tools/evidence/entries/, steps.json, test-mode-only overrides, the merge-base oracle,
planted roots and Python-compatible JSON. The decisions below (W1-W9) are the M4 specifics, shared with MG-941 where
noted. Each is a reversible lead decision of 2026-12-07.

## W1. E51 split source

- Decision: for the test split the step list makes one declared call `studio theory fixtures generate --split test
  --out <run>/split-gen --json` (recorded); the analysis compares each group's sha256 in the result with
  tests/r6/theory/fixtures/manifest.json (read from the root, its sha256 written into steps.json `inputs`) and lists a
  differing group as `fixture_mismatch`. For the dev split (test mode only) the step list lists the committed dev files
  (name, sha256) in steps.json and the analysis reads them from the root with the hash check, as the old `materialise`
  read them. The step list copies each passage's notes and MGL file into `<run>/split/` as today (they are argv
  inputs of the `theory check` calls).
- Rationale: MG-924 regenerates the version 1 test split byte-identical to validity.generate (its acceptance), so the
  call replaces the Python generator without changing any byte; group hashing semantics are the same
  (`set_hash` of path to sha256), pinned by a test on the dev split.
- Alternatives: keep validity.generate in the step list (rejected: the owner moved the generator to C++; it is ~1,000
  lines of Python logic).

## W2. E51 reference findings as listed run files

- Decision: theory_reference stays Python and unedited. The step list runs `ref.check(doc, version=1)["findings"]` per
  scored passage and per observed song unit and writes `<run>/reference/<unit>.json` (Python-compatible JSON, D8),
  listed in steps.json `reference: [{unit, path, sha256}]`; the analysis refuses a missing or mismatched file with
  `recorded.missing` / `recorded.hash_mismatch` (same order and attempt line as MG-909 FR-010).
- Rationale: the reference must stay outside the product (inventory review I2) and the analysis must be a pure function
  of listed files.

## W3. E51 detector and match key in process

- Decision: the analysis calls mg_core's theory fixtures `detect` on the notes document and the JSON match key
  (`jsonMatchKey`) for product, reference and label findings. The key is rendered as Python's `str(tuple)` (single
  quotes unless the string holds one, `None`, nested tuples with the one-element trailing comma) for two uses that
  depend on it byte for byte: `sorted(cands, key=str)` ordering and the `key` field `list(map(str, k))` in
  disagreement rows; the planted-negative candidate `(rule, "planted_negative", voices, tick, ())` uses the same
  renderer (tick may be None). `sorted(subtypes.items(), key=str)` is reproduced the same way.
- Rationale: the detector code is the generator's (MG-924 independence check forbids product checker includes), so
  using it in the analysis keeps the three-way comparison independent; the C++ match-key string is not the Python
  tuple repr, so a renderer is needed.
- Test: a pinned test compares keys and `str` renderings with validity.py on every dev passage (captured fixture of the
  Python side, pinned by sha256).

## W4. E51 kappa

- Decision: the entry's local kappa formula is ported exactly (`po`, `pa`, `pb` as int sums divided by n, `pe == 1`
  gives 1.0, NaN without pairs) and passed as the statistic to mg_core `clusterBootstrapCi` (resamples 10,000, seed
  20261203, level 0.95, effect `cohen_kappa`), with each (product, reference) pair encoded as the double `2a + b` and
  clusters in passage order (sorted label names). MG-721's validated `cohenKappa` is not substituted (the entry says
  the run of record compares the two; changing it here would change output).

## W5. E48 text files, corpus loader and stage 2

- Decision: the step list keeps the file assembly (statement text plus LF; stored items' facts JSON and item text via
  `stored_facts` and `item_text`; mock texts with `{value + shift:.3f}`; critic lines with `{value:.3f}` and bar ranges)
  because these are the argv inputs of the calls, and keeps `load_stored` (corpus.py and stored_subset, unchanged).
  The loaded items (id, index, stage, label, cited fact ids) and the facts left out, or the loader's reason text, go into
  steps.json. The analysis does the verdicts, tallies, arm counts, consistency totals and outcome.
- Note: `stored_facts` and `item_text` are text preparation for an argv file, not statistics; FR-001's source check
  allows them by name. If the 120-line bound is exceeded, they move to `mg_evidence entry step --entry E48 --step
  stored-inputs` (D1 `step` subcommand) with a byte-identity test.
- Stage 2 decision on stage 1 pass: the step list needs the stage 1 verdict to choose its next calls, so it calls
  `mg_evidence entry step --entry E48 --step stage1` (the analysis's stage 1 part, written to `<run>/stage1.json`) and
  branches on its `passes`; the final `entry analyze` re-reads the same recorded files (adaptive pattern of the plan:
  the Python list picks the next call, the C++ computes).

## W6. E49 adaptive loop

- Decision: the successive-seed and byte-arm loops stay in the step list (the next call depends on the previous
  reply's `cases` and exit code); each call is recorded and listed in steps.json with arm, seed and document. The loop
  reads only `cases` and the exit code (both classed required-on-success from the emitter). The analysis classes
  findings, builds the arm summaries, roundtrip rates, predicate, rule of three and outcome, and recomputes the
  `incomplete` list from steps.json (`short_of_target`, excluded calls), giving the old texts.
- `ctx.short(str(doc))` paths in roundtrip findings and `seed_documents` are written by the step list into steps.json
  (runner-owned shortening), so the analysis never shortens paths itself.

## W7. Equivalence inputs and bounds

- E51 (D): committed dev split; song stratum on 2 development MGL songs under `main-01`, `main-02` on a planted root,
  seed 20261203 (a dev seed use for a non-registered song), LIMIT 2, RESAMPLES 200 on both sides.
- E48 (S): `studio validity critique-set write --seed <non-registered seed> --out <planted root>/tests/r6/critique/validation_set`
  with its manifest and facts, LIMIT 12 (the old test's bound), 2 songs; one P case with a planted stored-items list
  (stored arm path) and one with no corpus (not-run path).
- E49 (S): 2 development MGL documents under the seed-document names and 1 under the Round 5 path, TARGET 300,
  MAX_CASES_PER_CALL 100 on both sides; P cases are planted fuzz replies with each finding kind.
- Old side: the module-constant shim (spec Clarifications); new side `--test-overrides`. The runner's
  missing-predecessor not_run case on a planted root. Never `--bin-root`, never registered mode.

## W8. Test files disjoint from M1-M3; failing-verdict guard

- Decision: tests/evidence/entries/m4/ holds one C++ test program for MG-940 and MG-941 and `equiv.cmake`, registered
  from one include line. Each `research.r7_equiv_eNN` CTest prints `OK` only when the verdict is ok and also sets
  `FAIL_REGULAR_EXPRESSION` on `"verdict": "different"|technical_failure`. Per entry, a planted failing verdict (one
  field changed in a copy of the new result) runs through the same CTest wrapper as CTest
  `research.r7_equiv_eNN_failing_verdict` with `WILL_FAIL TRUE`, so it passes only if the wrapper fails on it (spec
  FR-020: each equivalence CTest's guard is shown to fire).

## W9. Required versus optional keys (condition 10)

- Decision: each key in the contract table is classed from its emitter with src file:line; the implementing agent
  confirms every line at the branch's main merge-base and fills the census in each report. Known optional keys
  (preliminary): E49 `valid`, `invalid`, `production_coverage`, `alternative_coverage` (written only on the grammar and
  uniform branch, src/cli/studio_mgl.cpp:201-206) and `parsed`, `compiled`, `refused` (bytes branch,
  src/cli/studio_mgl.cpp:178-180), old default: key absent from the arm summary (kept). E48 consistency `totals`,
  `repeat_identity`, `pairs` are written on every success path (src/cli/studio_critique_consistency.cpp:91-97):
  required, so the old `.get(..., 0)` defaults become exit 5 on planted missing-key inputs only (declared difference).
- Plan text note: round7-plan.md mentions "studio stats proportion" for E48/E49; per D4 the analysis calls the same
  mg_core functions in process (`prop` is a plain k/n with no interval, ported as is), so no `studio stats` call is
  added (O10 would flag it).

## E51/E48/E49 findings

- E51's song stratum reads registered R6-004 songs; equivalence never uses them (W7).
- E51 writes `per-rule.json` through `clean()` (NaN to null) but `disagreements.json` without it; the C++ keeps that
  difference (no NaN can occur in disagreements).
- E48's stored-arm failure reason embeds the Python exception (`ModuleNotFoundError: ...`); it stays produced by the
  Python loader in the step list, so the text is unchanged.
- E49's `ctx.bin_dirs` check (no release binaries) stays in the step list and is passed as `context.no_binaries`.
