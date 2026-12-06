# Contract: studio mgl commands and the MCP grammar tool (MG-751)

Copy of specs/751-mg-751-agent-facing-mgl-studio-commands-and-grammar-bun/contracts/mgl-studio-cli.md (MG-751, R6-173).

All commands: `midigenesis_ws studio mgl <verb> ... --json`, envelope mg.studio.cli/1, side effect read, no song
needed, exit classes 0, 2, 3, 4, 5, 7 only. Verdicts are `result.outcome`.

| Command | Options | Result | Errors |
|---|---|---|---|
| `mgl grammar` | `--format ebnf\|json` (default json) | format, text, sha256, path | studio.usage.mgl_format (2) |
| `mgl diagnostics` | `--list` or `--explain CODE` | codes [{code, stage, severity}] or entry + fixable | studio.usage.mgl_code (2, nearest code) |
| `mgl fuzz` | `--mode grammar\|uniform\|bytes`, `--seed S`, `--cases N` (1..5000, 200), `--mgl FILE` (bytes) | FuzzRun, outcome clean\|findings | studio.usage.mgl_fuzz (2), studio.io.mgl (3) |
| `mgl roundtrip` | `--mgl FILE` | properties P1..P5, outcome holds\|fails | studio.io.mgl (3), studio.parse.mgl (4) |
| `mgl validate` | `--mgl FILE`, `--fixes` | ok, diagnostics (fixes only with --fixes) | studio.parse.mgl (4), studio.validation.mgl (5) |
| `mgl repair` | `--mgl FILE`, `--provider mock`, `--info code\|locator\|hint\|fix` (default fix) | RepairTurn | studio.provider.unavailable_in_cli (7), studio.usage.mgl_file (2) |

MCP tool `mgl.grammar` (clients see `mgl_grammar`): input `{"code"?: string}`; output `{"grammar": <grammar JSON>}` or
`{"entry": <registry entry with fixable>}`; read-only, offline; an unknown code is a tool error naming the nearest code.
Not part of any in-app role subset.
