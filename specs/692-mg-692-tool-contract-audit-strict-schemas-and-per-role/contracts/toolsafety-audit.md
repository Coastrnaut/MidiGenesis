# Contract: `studio toolsafety audit` (MG-692)

Usage: `midigenesis_ws studio toolsafety audit [--json]` (also `midigenesis_studio_core`). No song needed; `--project` and `--input` are accepted and not read. Writes nothing; `--dry-run` changes nothing.

| Exit | Code | When |
|---|---|---|
| 0 | | census has no finding (`pass` true) |
| 2 | studio.usage.* | unknown option or extra words |
| 5 | studio.toolsafety.audit_failed | one or more findings; message "N finding(s): code tool role path; ..." (first ten) |
| 1 | studio.internal | unexpected failure |

Result (exit 0): the census of data-model.md. Human output: `toolsafety audit: T tools (R registry, S song), 20 roles, 0 findings, pass`.

Golden census: `tests/cli/studio/toolsafety/census.golden.json`; update only with
`mg_core_tests r6_toolsafety_audit_check census tests/cli/studio/toolsafety/census.golden.json --write` and commit the change for review.

Tests: core.r6_tool_contract_audit, cli.r6_toolsafety_audit, governance.r6_role_subset_census.
