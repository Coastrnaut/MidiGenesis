# Data model: MG-863

- **Step plan** (`<work>/plan.txt`): lines `<out>` TAB `<arg>`...; `<out>` is a file name under `<work>` or `-` (output
  discarded). Written by `plan`, read by the driver.
- **Step outputs**: product JSON (calibration report, ranking report, signed-rank/holm/corr/alpha results, analyze
  reports), named by the plan.
- **Case**: one comparison unit with a label used in defect lines and `--perturb` (calibration `<style>/<metric>`,
  ranking `<policy>/<id>`, study/validity `<index>`, song fit `<song>/<track>/<key>`).
- **Parity baseline** (`tests/oracles/stats/parity-baseline.json`): `calibration_targets`, `ranking_candidates`,
  `ranking_policies`, `study_cases`, `validity_cases`, `math_text`, `euclid_args`, `euclid_text`, `xoshiro` (seed ->
  text).
- **Oracle target list**: MG-843's build-generated `<build>/oracles/oracles.targets`, now with `mg_oracle_stats`.
