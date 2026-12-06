# Contract: MGL round-trip property suite (MG-734)

- Report schema `midigenesis.mgl.roundtrip.v1`: `{"sets": {"<set>": {"documents", "invalid", "properties": {"P1".."P5":
  {"checked", "held", "failed", "skipped", "skip_reasons": {...}}}}}, "counterexamples": [...]}`.
- Counterexample file (`tests/r6/mgl/roundtrip/counterexamples/*.json`): `{"property", "set", "seed", "input_sha256",
  "statements_before", "statements_after", "text"}` with `dump(2)` + LF.
- Tests print `<program>: OK ...` on success, `FAIL: <reason>` lines and exit 1 otherwise.
- No product behaviour change; the formatter hook exists only in the checker options.
