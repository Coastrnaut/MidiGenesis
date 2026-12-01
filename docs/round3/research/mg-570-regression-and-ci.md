# MG-570 Regression and CI: research notes

Three new sources (S940..S942), all official tool documentation read once on 2026-12-01.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S940 | Kitware, ctest(1) reference | Run Tests: `-N, --show-only` | Lists the tests that would run without running them. | The registered set per preset at a commit comes from a configure only; comparing it with the gate log finds tests that never ran. | Summary count only; parsing CMakeLists | `governance.gate_evidence_negative` (missing/extra), live `ctest-list` |
| S941 | Kitware, SKIP_RETURN_CODE property | Property description | A test returning its skip code is reported Not Run, not failed. | A green percentage can hide skips, so not-run, skipped and disabled results refuse. | Trust the percentage | `governance.gate_evidence_negative` (skipped, not run, disabled) |
| S942 | GitHub, gh run view manual | Options; JSON fields | `--json` gives databaseId, headSha, status, conclusion, jobs, url; `--log`, `--job` give logs. | Reading the exact commit's run read-only yields a CI verdict without tokens in scripts. | REST with tokens; scraping | `governance.gate_evidence_negative` (CI cases), live `verify --ci` |

Limitations:

- `ctest -N` lists configure-time registrations; a test that registers but is filtered by a preset filter would show as
  missing (none of the presets filters today).
- The hosted CI tests Release only (Debug compiled, not tested) and has no Qt-free core job; core evidence comes from
  the native gate.
- The CI verdict is a snapshot at the time of checking; re-runs can change it.
