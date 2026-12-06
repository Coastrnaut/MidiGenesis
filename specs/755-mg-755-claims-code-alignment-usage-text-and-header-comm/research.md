# Research: Claims-code alignment (MG-755)

- Decision: the album usage is the reference verb list; each listed verb is also run with `--help`. Rationale: the
  option table and the dispatch in ws_cli.cpp both drive the album usage; a CLI-level test sees what users see.
  Alternative: parse the C++ option table from source - brittle and not user-facing.
- Decision: the core test reads the number from the header comment (clarify Q2). Rationale: comment and code move
  together; no hard-coded 39. Alternative: hard-code 39 - would need edits on every catalogue change.
- Source of the mismatches: RP-168 N9 and N10.
