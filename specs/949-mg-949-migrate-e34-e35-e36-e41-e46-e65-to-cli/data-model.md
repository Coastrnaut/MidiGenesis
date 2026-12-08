# Data model: MG-949

## steps.json (mg.entry.steps/1) per entry

| Entry | Fields besides schema, run_id, entry, context |
|---|---|
| E34 | root, help_call, arms {compliant, ignorant, screen_off: call number or null} |
| E35 | audit_call, fuzz_call (null when the audit gave no census) |
| E36 | no_binaries, help_call, probes {audit, propose_only, limits: {seed: call}} |
| E41 | root, no_binaries, help_call, metric_call, canary_call, counterexample_files {call: [short paths]} |
| E46 | no_binaries, help_call, census_calls [call per census] |
| E65 | help_call, probe {realise_call, adherence_call}, cells [{preset, brief, realise_call, adherence_call}] |

A call number names one listing line of recorded/index.jsonl (MG-909); null means the call was not made.

## Run files (unchanged from the old scripts)

| Entry | Files |
|---|---|
| E34 | cases.jsonl |
| E35 | per-class.json, counterexamples.json, coverage.json |
| E36 | cases.json |
| E41 | pairs.json (and the studio's counterexamples/ folder) |
| E46 | bench-census-1.json, bench-census-2.json, cells.tsv |
| E65 | per-preset.json (and the step list's briefs/ files and the studio's cells/ files) |

## Constants (entry describe)

Each entry's table holds every module constant of the old script (names and values), the deviations and the
test-mode overridables of research X5.
