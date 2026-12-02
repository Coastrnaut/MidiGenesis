# MG-588 Automatic provider parameters: evidence

This was a worktree agent run on 2026-12-01, on top of the MG-587 commit `9d44a9f9`. No provider was contacted. The
model entries are hand-written in the documented List Models shape. The connect path uses a scripted MOCK models port.

| Log | What |
|---|---|
| configure-core.log, build-red-core.log | Core-only Release build of `model_parameters_check` against a stub |
| red-core.log | Red phase: `core.model_parameters` fails (0xc0000409) against the stub |
| build-core.log, green-core.log | Core-only Release build after the swap. The first green attempt still ran the stub, because the copied implementation kept an older timestamp and MSBuild skipped it. After touching the file, `model_parameters_check: OK`. `green-core.log` is the earlier ctest record. See `green-core-final.log` |
| build-release.log | Full Release build (MG-587 and MG-588) |
| green-release.log | Targeted Release suite of 29 tests: MG-588 and MG-587 tests, provider regressions, architecture, research, docs and hygiene. 29/29 passed after the fix described below |
| test_provider_parameters-verbose.log, test_provider_parameters_panel-verbose.log | Per-slot QtTest output. The final counts are 10/10 (after convergence task T020) and 9/9 |
| core-build-release.log, green-core-final.log | Full core-only Release build, then `core.(model_parameters, claude_connect, provider_routing, standalone)`: 4/4 passed |
| build-converge.log, green-converge.log | Convergence task T020 (notice on the connect path): 6/6 targeted tests passed |

## First full run

The first full run failed one regression: `test_provider_settings::noHardcodedModelIdInProductSources`. That MG-172
guard forbids model ids in product sources, and the first family table was keyed by id prefixes. The table is now keyed
by the display-name family the provider reports, such as "Claude Opus 4.5". The suite was rerun after that change.

## Limitations

- The family table reflects the documentation on the access date (S1032, S1033). It is used only when the model list
  omits a field.
- No real model list was observed. The effect of effort on musical quality is not measured.
