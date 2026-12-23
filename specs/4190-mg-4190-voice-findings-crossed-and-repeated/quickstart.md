# Quickstart: MG-4190

Build: `--target mg_core_tests midigenesis_ws` (and the theory CLI test programs).
Run: `ctest -R "^(backlog\.mg_4190\..*|.*theory.*voice.*|.*voice_consistency.*|.*semantic_merge.*)$"` (names fixed in tasks.md).

| AC | check | planted fault |
|---|---|---|
| AC-1 crossing C4-A4 against G4-D4 | theory check of a two-track song: 0 parallel-fifths findings, 1 counted `crossed_parts` | crossed pairs not re-judged |
| AC-2 B4 B4 C5 / B4 B4 A4 | theory check: 0 / 1 unresolved-leading-tone findings, counted `repeated_then_resolved` / `repeated` | repeat judged by the next note |
| AC-3 true parallels, true unresolved, crossing still parallel by part | same findings as today | crossed pairs always counted |
| AC-4 values | voice consistency check: values equal the baseline; (findings + counted) / observations == raw | counted places dropped from the invariant |
