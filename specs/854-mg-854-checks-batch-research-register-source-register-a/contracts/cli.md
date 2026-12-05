# CLI contract: MG-854 (R6-278)

All subcommands accept `--root DIR`, `--files FILE` (ignored) and `--self-test`; exit 0 ok, 1 defects, 2 usage/input.

| Subcommand | Arguments | Output |
|---|---|---|
| research-register | `[--file PATH] [--register MD] [--plant DIR]` | `ERROR ...` lines + `FAIL: N violation(s)`, or category/verification/excluded lines + `OK: N sources, 165/165 features covered (S by source, R by rationale)` |
| source-register | `[--register PATH] [--markdown PATH] [--format text\|json] [--strict] [--plant DIR]` | `<SEVERITY> <rule>: <detail>` lines + `source register: E errors, W warnings` (or JSON); `ERROR usage:`/`ERROR io:` on stderr |
| research-review | `[--sources PATH] [--review PATH] [--plan PATH] [--plant DIR]` | `ERROR <rule>: ...` lines + `research review: ...` summary; `ERROR input: ...` exit 2 |
| protocol | `check` \| `freeze VERSION [--by NAME]` \| `manifest FILE`; `[--plant DIR]` | `PROTOCOL ...`/`MANIFEST ...`/`REFUSED ...` lines; `protocol clean (...)`, `frozen version N`, `manifest valid (NAME)`; `error: ...` exit 2 |

Self-test summary lines: `research register selftest: N/N cases passed`, `source register selftest: N/N cases passed`,
`research review negative: N/N mutations rejected, 0 failures`, `protocol selftest: N/N cases passed`; the merge driver
prints `source register merge cases: OK`.
