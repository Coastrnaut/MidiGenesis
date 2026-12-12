# Research: MG-1071

## R1 Where the audition pair is written
- Decision: export module (`export/audition_pair`), using the existing SMF writer and durable file writer.
- Rationale: export already writes files and has the recorded edge to generators; generators stays IO-free.
- Alternatives: MG-1045's blind listening packet (kit tool, later; it can consume these files).

## R2 Fold counting without changing output
- Decision: an overload with an out-parameter counter; the old signature forwards with nullptr.
- Rationale: compiled notes and existing diagnostics stay byte-identical when the option is off (FR-007).

## R3 MCP output versioning
- Decision: additive `relation` property; `tool_version` unchanged; catalog fixture updated.
- Rationale: existing consumers read the same fields; strict schemas list the new property so validation passes.
- Alternatives: bump tool_version (changes every provenance block and existing fixtures, violating FR-006).

## R4 Default voice choice
- Decision: `unset` for imported songs, `highest` for generated ones.
- Rationale: an imported sketch may hold any voicing, so the person must choose (AC04 negative); generated songs keep
  MG-1070's behaviour.
