# Data Model: MG-891

## Seams block (`analyze --all` output key `seams`)
- Value: exactly `analysis::seamReportToJson(analysis::seamReport(score))` of the analysed head score:
  schema `mg.seam_report/2`, per-boundary entries, song values, cadence theory and scored-notes hashes (MG-756, frozen).
- Present only when `--all` is given; absent otherwise (the baseline output is unchanged).
- With `--seeds LIST`: the block is of the analysed song (the `--seed` realisation, 1 when absent).

## Engine mode (parameter `engine-mode`, after MG-760)
- Values: `default` | `boundary-aware` (`kEngineModeValues`); absent means `default`.
- Valid only with an MGL input (`--input X.mgl`, `--mgl`, `--spec`); otherwise `studio.usage.engine_mode`, exit 2.
- Reaches only `mgl::CompileOptions::engineMode` of the realisation; recorded in `source` (`engine_mode`) when not
  default.
