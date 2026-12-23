# Quickstart: MG-4190

Build: `--target mg_core_tests midigenesis_ws` (and the theory CLI test programs).
Run: `ctest -R "^(backlog\.mg_4190\..*|core\.r6_theory_voice_.*|core\.voice_details|core\.r6_semantic_merge|cli\.r6_theory_check)$"`.

The theory check rows are slots of tests/cli/ws_provider/test_mg4190_theory_check_cli.cpp; the core checks of the same songs are in
tests/r6/theory/voice/mg4190_findings_check.cpp. Planted faults: planted-4190-cross, -held, -repeat and -drop.

| AC | check | planted fault |
|---|---|---|
| AC-1 crossing C4-A4 against G4-D4 | theory check of a two-track song: 0 parallel-fifths findings, 1 counted `crossed_parts` | crossed pairs not re-judged |
| AC-1 a held note: G4 against D5-C4, C5 against C4-C6 | theory check: 0 parallel-fifths and 0 parallel-octaves findings, 1 counted `crossed_parts` each | a held note taken for a parallel |
| AC-2 B4 B4 C5 / B4 B4 A4 / B4 A4 / B4 C5 | theory check: 0 / 1 / 1 / 0 unresolved-leading-tone findings, counted `repeated_then_resolved` / `repeated` / none / none | repeat judged by the next note |
| AC-3 true parallels, true unresolved, crossing still parallel by part (an octave through a crossing) | theory check: same findings as today | crossed pairs always counted |
| AC-4 values | voice consistency check: values equal the baseline; (findings + counted) / observations == raw | counted places dropped from the invariant |
