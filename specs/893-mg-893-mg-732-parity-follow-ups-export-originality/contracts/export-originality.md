# Contract: studio export --originality-screen and the audit reason (MG-893)

## CLI
`midigenesis_ws studio export --format package --out DIR --originality-screen [--dry-run] [--overwrite] [--json]`
- Writes the bundle with `originality_screen.json` (schema midigenesis.originality_screen/1, outcome `not_screened`:
  no reference sources), listed in the bundle manifest.json; every bundle file equals the studio window's bundle for the
  same revision.
- `--originality-screen` with `--format` other than `package`: exit 2, `studio.usage.originality_screen`, nothing written.
- `--dry-run`: lists the bundle folder only, writes nothing.
- Without the option: unchanged output.
- Script param (`studio run`): `{"command":"export","params":{"format":"package","out":"pkg","originality_screen":true}}`.

## Parity check (`r6_cli_parity_check map`)
- New defect kind `audit`: "<item>: the audit names studio:<cmd> but the map shows <mapped>; give `audit_reason`" and
  "<item>: `audit_reason` is stale (the audit and the map agree)".
- Report section "Studio action audit rows the parity map disagrees with": columns IA item | audit coverage | parity map
  | reason.
- Planted: `audit-missing` (reason removed from a disagreement row) and `audit-stale` (reason added to an agreeing item)
  each fail the map check.
