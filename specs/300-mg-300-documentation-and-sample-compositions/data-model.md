# Data model: MG-300

## VerifiedBlock
- `file` (repo-relative path), `line` (1-based line of the opening fence)
- `steps`: list of Step
- Scratch directory: fresh per block; `examples/` and `docs/samples/` copied in read-only use.

## Step
- `command`: argument list (POSIX split); `argv[0]` in {`midigenesis`, `midigenesis_mcp`}; otherwise defect `foreign-command`
- `expect`: ordered list of patterns (`...` = any text); matched as subsequence of output lines (stdout then stderr, CRLF normalized, surrounding whitespace ignored)
- `exit`: int (default 0)

## CountMarker
- `kind` in {strategies, metrics, presets, mgl-constructs, mcp-tools}; `value` int; `file`, `line`

## Sample (docs/samples/samples.json, schema `midigenesis.samples` v1)
- `id`, `title`, `file` (relative to docs/samples), `args` (argument list after `midigenesis`, output path `{out}`), `seed`, `sha256`, `bytes`, `notes` (what produced it)

## Defect classes (checker output prefixes)
`DRIFT`, `EXIT`, `FOREIGN`, `COUNT`, `COUNT-KIND`, `GENERATED`, `MODEL`, `LINK`, `ANCHOR`, `SAMPLE`.
Exit codes: 0 clean, 1 defects, 2 usage/tool missing.
