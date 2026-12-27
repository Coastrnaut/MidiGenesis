# Outside converge: MG-4195 (the export says when a muted part is written)

Date: 2026-12-24. Commit: fc642405e1. Batch: batch-04 (outside converge, decision 446 A3, 5b).
Outcome: converged (0 gaps).

Entry point: `midigenesis` (src/cli/main.cpp dispatch :3840 `export` -> cmdExport :1411; :3843 `midi-export` -> cmdMidiExport :3160).
Chains: bundle `export --dir` cmdExport :1412-1441 -> exportOne :1249 -> :1265 `muted_part:` lines (leftOut = --exclude-muted);
`export SONG --out` cmdExport :1412 -> cmdExportPlanned :1336 -> :1406 (no option hint, before `wrote`);
`midi-export` cmdMidiExport :3160 -> preview returns early :3202 -> :3222. Wording: exporter::mutedPartLines src/export/package.cpp:1519-1528.
Tests (both tier_gate, both Passed in gate 2): core.mg4195.muted_part (tests/core_standalone/mg4195_muted_part_check.cpp),
cli.mg4195.muted_part (tests/cmake/mg4195_muted_part_cli.cmake: export, midi-export, export --out, with and without --exclude-muted,
byte comparison, PF-1 silent).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 one line per muted part, track order, number, name or role | main.cpp:1265, :1406, :3222 -> package.cpp:1519 | core.mg4195.muted_part, cli.mg4195.muted_part Passed | `muted_part: track 2 'Pad' ...`; checked by both | none |
| FR-002 in / left out wording, counts, no hint for --out | package.cpp:1528; :1406 passes optionHint false | core (noHint) and cli Passed | "is in the MIDI files with its 1 note, so it plays there (--exclude-muted leaves it out)", "is left out of the MIDI files (1 note)", "with no notes"; checked | none |
| FR-003 files byte for byte unchanged | only printing added; writers untouched | cli.mg4195.muted_part byte comparison (PF-2) Passed | none | none |
| FR-004 no muted part, no line | package.cpp:1519 empty result | core and cli (unmuted song) Passed | none | none |
| SC-001 two lines each command, both options | as FR-001/002 | cli.mg4195.muted_part Passed | checked | none |
| SC-002 0 differing bytes | as FR-003 | cli.mg4195.muted_part Passed | none | none |
| SC-003 check fails on silent output | PF-1 inside the cli test | cli.mg4195.muted_part Passed (its PF-1 step) | none | none |
| SC-004 export --out: two lines before `wrote`, no hint, same file | main.cpp:1406 | cli.mg4195.muted_part Passed | checked | none |

No gaps. Note: T014 (red runs with the two planted patches) is open; the in-test PF-1 already shows the check fails on silent
output. docs/cli/README.md:2740 and :2743 carry the user text.
