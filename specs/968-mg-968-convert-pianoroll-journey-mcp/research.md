# Research: MG-968

## R1 Python canonical JSON text (journey checker)
- Decision: a test-local pretty writer over mgh::JsonValue reproducing `json.dumps(obj, sort_keys=True, indent=2)`:
  objects `{\n<indent>"k": v,\n...\n}`, empty object `{}` and empty array `[]`, arrays one item per line, keys sorted
  by code point, strings with `ensure_ascii` escapes (`\"`, `\\`, `\n`, `\r`, `\t`, `\b`, `\f`, other < 0x20 and
  >= 0x7F as `\uXXXX`, astral as surrogate pairs), integers as written, floats accepted only when their spelling equals
  Python repr (shortest round trip via std::to_chars), then a trailing LF.
- Rationale: FR-005; the check compares the file text with this rendering.
- Alternatives: comparing parsed values only (drops the canonical-form rule).

## R2 MCP stdio
- Decision: MG-966 `Session` (stdin kept open, readLine with 15 s / 30 s timeouts, closeStdin, wait). Messages written
  with compact JSON (`json.dumps` default separators `", "` / `": "` are not required by the server; the server reads
  any JSON) - the request bytes need not match Python's byte for byte; replies are parsed.
- Rationale: verdicts depend on replies, not request spelling. The transcript option writes the same JSON structure.

## R3 Piano-roll reference data
- Decision: GM1 47-name table copied verbatim from the old oracle (hand-written constants), percussion channel rule
  `channel = note % 20 - 2` lines as dumped; keyboard: NAMES table and octave formula for m in {3,4,5}. Dump input either
  from the product check (`<runner> --program <check> --dump`) or `--dump-file` (planted).

## R4 Adversarial fixture generator in CMake
- Decision: cmake -P builds each line with `string(CONCAT)` from the same templates and writes with `file(WRITE)` in
  binary-safe LF form; the freshness test compares with `file(SHA256)` and a byte compare (`cmake -E compare_files`).
- Risk: the Python file uses `%`-formatting and JSON escaping of names; each line is copied as a literal template, so
  only ids and names are substituted, as in the old file.

## R5 Process journey record
- Decision: same steps, same record schema (mg.round5.journey/1, evidence_class scripted-mock), same redaction (ids,
  tokens, times, paths dropped), canonical writer from R1; comparison with oracles/cli_album_process.json by text.
