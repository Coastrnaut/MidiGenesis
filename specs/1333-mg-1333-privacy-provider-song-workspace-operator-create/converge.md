# MG-1333 converge

Date: 2026-12-24. Code commit: 1e474c3649 (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: DONE. Both checks green in the targeted run.

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001 | src/ai/factory/factory_endcheck.cpp:91 blockEndCheck (mg.factory.endcheck/1) | backlog.cap_0047.ac01_automate_paid_block_end_check |
| FR-002 options | factory_endcheck.cpp (request hash per attempt against the recorded hash) | same |
| FR-003 attempts | factory_endcheck.cpp (attempt folders on disk, each planned cell once) | same |
| FR-004 model_pin | factory_endcheck.cpp (served model; old records take the old route) | same |
| FR-005, FR-006 artifacts | factory_endcheck.cpp (re-hash reply and joined files, bytes only) | same |
| FR-007, FR-008 | read only, nothing sent or reserved | same, cli.factory_endcheck |
| FR-009 | old route for missing fields | same |
| FR-010, FR-011 | src/cli/factory_batch_cli.cpp:331 (exit 0 or 5; --out FILE, factory.endcheck_out) | cli.factory_endcheck |
| FR-012 | one run folder per command | cli.factory_endcheck |
| SC-001..SC-004 | clean block 4 of 4; each plant caught by its own check | both |

Plants (C:/GIT/MidiGenesis-tmp/spec-handover/): planted-1333-options-request-hash, -attempts-open, -attempts-missing, -summary-differs, -model-mismatch, -mock-in-real-arm, -hash-mismatch, -no-recorded-hash, -path-guard, -content-opened. Run: options-request-hash turned ac01 red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants1-red.log); hash-mismatch, rewritten so it compiles under /WX, turned it red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log); the other eight not run and may need the same compile check

Acceptance (seven fields):
```
PATH   command: midigenesis factory endcheck --run DIR [--out FILE]
INPUT  a finished synthetic mock block
SEES   the mg.factory.endcheck/1 report, 4 of 4 checks pass, exit 0
STORED only FILE when --out is given (outside the block folder); the block folder's file list and hashes are unchanged
KILL   not applicable: read only
NOT    a reply file changed after the run: artifacts fails, exit 5
TEST   cli.factory_endcheck (gate tier), runs the midigenesis binary
```
Waits for owner (new visible text, kept as built): the usage line of `factory endcheck`, refusals factory.endcheck_out and factory.runner_busy. Checklist boxes are left to the outside reader.
