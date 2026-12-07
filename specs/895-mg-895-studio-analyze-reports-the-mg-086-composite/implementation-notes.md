# Implementation notes: MG-895 `studio analyze --composite`

## Design

- One shared core rule: `analysis::chooseCompositeProfile(Composition, optional explicit weights)` in
  include/midigenesis/analysis/analysis.h and src/analysis/analysis.cpp returns the profile, its source (`explicit`,
  `project`, `default`) and the note. The MG-634 rule and both note texts moved verbatim from legacy `cmdAnalyze` in
  src/cli/main.cpp, which now calls the helper. Legacy output is byte-identical (pinned in the test).
- `studio analyze` (src/cli/studio_album_export.cpp) gains `--composite` (boolean) and `--weights NAME` (string,
  1..64). With `--composite` the answer gets a `composite` object: `profile`, `score`, `coverage`, `basis`, `source`,
  `note` (only when the default profile was used, the legacy `profileNote` text), `excluded` (unknown metric ids, never
  scored as 0) and `interpretation` = "explained estimate, not a judgement of quality". The score is
  `analysis::compositeScore(analysis::computeMetrics(score), profile)`, the same calls legacy makes; there is no second
  implementation.
- Refusals, before anything is read or scored: `--weights` without `--composite`, and an unknown profile, exit 2 with
  `studio.usage.weights`.
- Without `--composite` the answer is unchanged (no key added; report bytes pinned from the pre-feature build).
- Catalog: params schema, an optional `composite` object in the output schema, the example
  `studio analyze --composite --input {song} --json`, and the row summary. Regenerated:
  docs/lab/reference/cli/command-catalog.md, docs/lab/engineering/rounds/round6/evidence-release/cli.md; updated
  docs/cli/README.md (studio analyze row) and the `analyze` row of docs/lab/reference/cli/parity-map.json (names
  `analysis::chooseCompositeProfile(` and `analysis::compositeScore(`).

## Tests

- `cli.r6_studio_analyze_composite` (tests/cli/studio/album_export/r6_studio_analyze_composite.cmake): fixtures made
  in the test's work folder only (a: `generate --preset techno --seed 7`, source project; b: the compile reference plan
  tests/fixtures/mgl/compile/reference.mgl, source default; c: a with `--weights jazz`, source explicit). Five fields
  equal legacy on `midigenesis_ws` and `midigenesis_studio_core`; note equals legacy `profileNote`; interpretation
  text; `excluded` an array; report equal with and without `--composite`; report sha256 pins (baseline and `--all`)
  and whole legacy output pins (with and without `--weights jazz`) taken from the pre-feature build; two refusals.
- No R6-004 song, E03 output or out/r6-holdout is read.

## Reversible decisions

- Opt-in flag rather than always-on (keeps pinned outputs and the MG-769 frozen build byte-identical).
- Unknown profile and `--weights` without `--composite` are usage errors in the studio family (legacy keeps its
  `compositeError` field).
- Pin manifest: the test file is classified `determinism` (rule added in tests/fixtures/pins-manifest.json).

## Merge note

MG-891 also changes `studio analyze` (engine mode, seams) on another branch. Whichever merges second regenerates the
command catalog page, the CLI reference and the parity row (both features add parameters and calls to the same row).

## After merging main (SC-002)

MG-885 (seam deviation 2, on main) makes the seam metrics use the V2 quantisation guard and record it, so the
`studio analyze --all` report of fixture a changed on main without this feature. The test keeps the pre-feature pin
as `_pin_all_v1` and checks version 2 (0aaaffca...), taken on the merged build; the report is still checked equal
with and without `--composite`, and the baseline report pin (28b3db77...) is unchanged. Catalog page, CLI reference,
parity report and the studio client api block were regenerated after the merge (MG-889/MG-893 options beside
`--composite`).

After the third merge of main, MG-877/MG-890 (sep/1) add `cadence_voice_separation` to the seam report, so the `--all` report pin moves to version 3 (ac3b8ae3...); version 2 (0aaaffca...) is kept as `_pin_all_v2`. The report is still checked equal with and without `--composite` apart from the composite block.
