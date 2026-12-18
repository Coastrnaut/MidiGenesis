# Contract: mg_repo_check interface-index

```
mg_repo_check interface-index [--root DIR] --inputs DIR [--write] [--self-test]
```

- `--inputs` holds `chart-parity.json` (written by `mg_core_tests chart_cli_parity_check --print-json FILE`).
- Reads ROOT: tests/resources/generated/reference/cli/studio-action-audit.json, tests/cli/studio/parity/parity-map.json,
  resources/ux/ia-catalogue.json (feature field), tests/governance/interface_index/map.json, .autonomy/ledger.json,
  specs/*/spec.md, src/** and include/** sources, and the committed index.
- Never walks .git, build, out, .claude or any path containing `holdout`.
- Output lines: `INDEX missing|extra|changed <kind> <program/>name`, `OWNER unresolved|unknown <kind> <name>`,
  `MAP unknown <key>`, then `interface index: <N> rows (cli=.. studio=.. ...), <D> defects`.
- Exit: 0 no defects, 1 defects, 2 input error (missing input, unreadable JSON, wrong schema).
- `--write` rewrites the index (LF, two-space JSON, trailing newline) before checking.
- `--self-test` runs planted in-memory inputs (clean index, each derivation path, missing, extra, changed, unresolved
  owner, owner not in the ledger, unknown map entry, read-only and unsupported rows) and prints
  `interface-index self-test: OK (<n> cases)`.
- Map and defect keys are `<kind> [<program>] <name>` (for example `cli midigenesis lanes set`, `mcp main chart.morph`,
  `schema mg.memory.event/1`).
- Also: `INDEX stale` when the rows match but the text differs (format), `INDEX duplicate` for a repeated key,
  `MAP bad support` for a support value other than read-only or unsupported. CRLF in the committed file compares as LF.

## Driver
`cmake -DRUNNER=<mg_core_tests> -DRC_EXE=<mg_repo_check> -DROOT=<repo> -DWORK=<dir> [-DMODE=check|write|selftest] -P tests/governance/interface_index/interface_index.cmake`

## chart_cli_parity_check addition
`mg_core_tests chart_cli_parity_check --print-json FILE` writes `chartCliParityJson()` and exits 0; other modes unchanged.
