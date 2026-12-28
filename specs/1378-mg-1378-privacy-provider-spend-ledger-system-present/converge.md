# MG-1378 converge

Date: 2026-12-24. Code commit: 1e474c3649 (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: DONE. All four checks green in the targeted run.

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001 | src/ai/factory/factory_run.cpp (usage.reasoning_tokens only from the endpoint's breakdown) | backlog.cap_0092.ac01_per_song_reported_tokens_tagged |
| FR-002..FR-005 | src/ai/factory/factory_song_usage.cpp:46 songTokenUsage, :86 JSON, :112 text line | same, cli.factory_song_usage |
| FR-006 | src/cli/factory_batch_cli.cpp:331 (read only; own options only) | cli.factory_song_usage |
| FR-007 | tests/tools/real_validation.cpp:2136 dryRequestBounds (whole-number bounds per request) | backlog.cap_0092.ac02_dry_bounds_vs_mock_usage |
| FR-008, FR-009 | real_validation.cpp cmdDryCompare (real.compare_mismatch, real.compare_not_mock) | test_real_validation_dry_compare |
| FR-010..FR-012 | no charged field, planted folders and mock only, labels and counts only | all four |
| SC-001..SC-004 | planted two-song run; planted dry run; comparison; pre-feature folder | all four |

Plants (C:/GIT/MidiGenesis-tmp/spec-handover/): planted-1378-unreported-summed, -reasoning-without-breakdown, -dry-bounds-no-growth, -compare-mismatch, -compare-not-mock, -compare-copies-charge, -compare-missing-as-reported. Run: unreported-summed turned ac01 and cli.factory_song_usage red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants1-red.log); compare-mismatch turned test_real_validation_dry_compare red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log); the five real_validation patches were rewritten to LF so they apply again; the others not run

Acceptance (seven fields):
```
PATH   command: midigenesis factory song-usage --run DIR [--json]
INPUT  a two-cell mock factory run (the mock reports no usage)
SEES   "cell 1 attempts 1 reported 0 missing 1 input - output - reasoning - (0 of 1) incomplete"; JSON mg.factory.song_usage/1 with null counts
STORED nothing: the run folder is unchanged (status.tsv compared before and after)
KILL   not applicable: read only, nothing paid or booked
NOT    a plain folder: factory.run, exit 3; another option: cli.usage, exit 2
TEST   cli.factory_song_usage (gate tier), runs the midigenesis binary
```
Waits for owner (new visible text, kept as built; the owner may reword): the usage lines for `factory song-usage` and `mg_real_run dry-compare`, the per-song line above, "dry-compare: X within, Y over, Z missing; nothing was sent", refusals real.usage, real.compare_read, real.compare_not_mock, real.compare_mismatch, cli.usage "factory <sub> does not take <name>". Checklist boxes are left to the outside reader.
