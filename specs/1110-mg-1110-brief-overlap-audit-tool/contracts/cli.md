# Contract: `mg_evidence audit` commands (MG-1110)

All commands: envelope `mg.evidence.cli/1` with `--json`; exit codes 0 done, 2 usage, 3 io, 5 validation, 7 refused.
Order of checks: usage, rules sha256 (exit 7 `evidence.refused.rules_sha256`), rules validation (exit 5
`evidence.validation.rules`), key location (exit 7 `evidence.refused.key_in_tree`), key form (exit 5
`evidence.validation.key`), inputs (exit 3 `evidence.io.read`, exit 5 `evidence.validation.briefs` /
`evidence.validation.input_format` / `evidence.validation.corpus`). Nothing is written before every check passes.

## `audit measure`

`mg_evidence audit measure --rules FILE --rules-sha256 HEX --briefs FILE --a ID --b ID`

Result `mg.audit.measure/1` (data-model "Pair result"). Values only; no text.

## `audit overlap`

`mg_evidence audit overlap --rules FILE --rules-sha256 HEX --briefs FILE --out REPORT [--corpus DIR]...
[--key-file FILE --log FILE]`

Writes REPORT (`mg.audit.report/1`, pretty JSON) atomically; with `--log` (needs `--key-file`) writes the flag log.
`--log` or `--corpus` without `--key-file`: exit 2 `evidence.usage.argument`. Result: `{report_sha256, flags_total, hard, review}`.

## `audit fingerprint`

`mg_evidence audit fingerprint --rules FILE --rules-sha256 HEX --key-file FILE --corpus-id ID --out DIR
--input FILE... [--format notes|musicxml|midi]`

Format from the extension when absent (`.txt` notes, `.xml`/`.musicxml` MusicXML, `.mid`/`.midi` MIDI; `.mxl`
refused). Note-list format: one note per line `pitch onset duration` (decimal ticks at 480 PPQ), `#` comments and
blank lines ignored. Writes `m2a.txt`, `map.tsv`, `manifest.json` in DIR (created; refused if it holds other files).
Result: the manifest.
