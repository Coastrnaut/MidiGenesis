# Contract: named test groups

| Group | Command | Selects |
|---|---|---|
| governance and docs | `ctest --preset windows-msvc-release-governance-docs` or `ctest --preset windows-msvc-release -L governance_docs` | every test named `governance.*` or `docs.*` |
| full Release without governance/docs | `ctest --preset windows-msvc-release` (unchanged name) | as before, excluding label `governance_docs` |
| core without governance/docs | `ctest --preset windows-msvc-core-release` / `-debug` (unchanged names) | as before |
| tiers | `ctest --preset <p> -L tier_fast` (also `tier_gate`, `tier_extended`, `tier_release`) and the existing tier presets | as before |

Gate: `-DGATE_TEST_LIST=<file>` (one exact name per line) or `-DGATE_TEST_LABEL=<label>`; `-DGATE_TEST_REGEX` stops the
gate naming both replacements.
