# CLI contract: MG-845 (R6-269)

All subcommands: `mg_repo_check <sub> [--root DIR] [--files FILE] [--self-test] <op> [options]`; exit 0 ok, 1 defects or
failed self-test case, 2 usage or unreadable input.

| Subcommand | Operation | Options | Output |
|---|---|---|---|
| design-tokens | check | - | `ERROR ...` lines, `design tokens: 3 themes, N pairs checked, min ratio X.XX, palette min dE Y.Y, K defects` |
| design-tokens | report | - | rewrites the generated contrast section of design-system.md |
| design-tokens | oracle | `--dump FILE` (palette dump JSON) or driver options | `ERROR ...` (first 20), `palette oracle: N values compared, K mismatches` |
| ux-wireframes | check | - | `ERROR ...` lines, `wireframes: 14 SVGs, N annotations, K defects` |
| ux-wireframes | render | - | writes 14 SVGs and the generated section of wireframes.md, `rendered 14 SVGs` |
| ux-baseline | verify | `--json J --md M --tasks T --inventory I` | `DEFECT ...` lines, `usability baseline: P plans, Q probes, R runs, K defects` |
| ux-baseline | check | verify options plus `--raw FILE --tool-exit RC --tool-stderr FILE --elapsed-s S --runs N` | as verify, plus rerun drift |
| ux-baseline | render | `--json J` | Markdown on stdout |
| ux-baseline | write | `--raw FILE --tool-exit RC --revision R --date D` | writes JSON and Markdown, `wrote ...` line |

Driver `tests/repo_check/drivers/r6-269-tool-check.cmake` (cmake -P): `MG_RC_EXE`, `MG_RC_CHECK`, `MG_RC_ROOT`,
`MG_RC_TOOL`, `MG_RC_TOOL_ARGC`/`MG_RC_TOOL_ARG<i>`, `MG_RC_ARGC`/`MG_RC_ARG<i>`, `MG_RC_WORK`, optional
`MG_RC_ADD_REVISION`, `MG_RC_ADD_DATE`, `MG_RC_GIT`. Runs the tool (TIMEOUT 600) and then the checker; fails when the
checker exits non-zero.
