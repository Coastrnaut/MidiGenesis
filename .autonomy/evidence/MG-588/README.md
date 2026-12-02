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

## After `git merge main` (Round 4 ledger extend, MG-582 tooling)

- `configure-after-merge.log`: the Release configure.
- `after-merge.log`: all `governance.*` and `docs.*` tests plus the MG-587/588 tests and `test_provider_settings`.
  89 of 90 passed.
- The one failure is `governance.ledger_extend_negative`, in `test_pre_extend_valid_with_round4_planned` ("current
  feature invalid" in the pre-extend fixture). That test and the ledger tooling come from main's MG-582 commits. This
  branch does not change `scripts/ledger.py`, `.autonomy/ledger.json` or `tests/scripts/test_ledger_extend.py`, so the
  failure is outside MG-587/588 and is left for the lead.
- The merge resolved conflicts in `scripts/research_check.py` and `tests/scripts/test_research_check.py`:
  - main's Round 4 feature ranges were taken;
  - the four-digit source ids (S1000+) were kept;
  - tests were added for a four-digit id being accepted and a five-digit id being rejected (36/36 pass).

## Limitations

- The family table reflects the documentation on the access date (S1032, S1033). It is used only when the model list
  omits a field.
- No real model list was observed. The effect of effort on musical quality is not measured.

## Amendment 2026-12-02: larger local output limit (owner follow-up)

The local derivation now follows the loaded context: min(max(context/4, 8192), 32768) per request, and
min(max(context/2, 16384), 32768) for a model the server reports as reasoning (`ModelMetadata::reasoning`, saved with
the metadata; LM Studio REST v1 `capabilities.reasoning`). max(1024, context/4) always stays for the input; the local
model ceiling is the loaded context (an override may go higher, never past the room for input). The local timeout is
60 s + output / 40 tokens per second within 300..900 s. Values for the owner's 66048-token context: 16512 tokens and
472 s (reasoning: 32768 tokens, 879 s). The Claude default stays 8192 (model metadata allows far more; the cap keeps
cost predictable and is already twice the 4096 at which MG-375 saw cut-off Claude answers); the AI song plan request now
uses the connection's derived limit instead of the planner's fixed 4096. Reason: the measured MG-375 runs, where the
owner's local reasoning model often filled max_tokens 8192 with reasoning at a 66k context. Evidence:
`output-limit-20261202/` (red: 8 core checks, 4 + 1 + 2 Qt slots failing; green: core OK, local detect 27/27, provider
parameters 10/10, e2e 7/7, parameters panel 9/9, AI song flow 4/4).
