# Outside converge: MG-4284

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature). Replaces the gate-2 converge on fc642405e1 (batch-00).
- Outcome: **gaps** (1)

Entry point: `midigenesis generate --prompt TEXT --read-back [--json]`: src/cli/main.cpp:725 -> `cmdReadBack` :684 ->
`ai::briefReadBack` :717 -> src/ai/brief_readback.cpp:58 -> `applyTempoWords(..., TempoWordRoute::Ranges)` :61 -> `readBackText`
:164-174 (range text :170-172). Song side uses the same route: main.cpp:462, :810, :864; src/evolution/lab_commands.cpp:138.
No MCP or studio entry point for the preview (CLI only, as the spec states).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result in join-r1-product.log) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 preview reads tempo words like a new song | main.cpp:725 -> :684 -> :717 -> brief_readback.cpp:61 | cli.mg4284.preview_tempo_equals_file (tier_gate, Passed); backlog.mg4284.tempo_line (tier_gate, Passed) | `read-back tempo: N BPM (...)`; yes | met |
| FR-002 fixed-range word names word, range, preset | brief_readback.cpp:170-172 | backlog.mg4284.tempo_line (whole line compared; Passed) | `inferred from "slow", the 60-80 BPM range, preset P`; yes | met |
| FR-003 moderate word: default of the preset | brief_readback.cpp:171 | both tests ("mid-tempo house"); Passed | `default of preset P`; yes | met |
| FR-004 JSON schema unchanged | main.cpp:719 readBackJson | backlog.mg4284.tempo_line (Passed) | - | met |
| FR-005 new/repeated song bytes unchanged | change only in brief_readback.cpp; song routes untouched | existing generate/golden checks in the product guards (4707 passed) | - | met |
| FR-006 every reader listed with verdict | doc (research.md rows match main.cpp:462/810/864, lab_commands.cpp:138, brief_readback.cpp:61) | n/a | - | met |
| FR-007 guide sentence | docs/guides/engines.md:1141 | n/a | guide text | met |
| SC-001 5 of 5 briefs equal | as FR-001 | cli.mg4284.preview_tempo_equals_file (Passed) | - | met |
| SC-002 no "low end"/"high end"/"default of" on ranged words | as FR-002 | backlog.mg4284.tempo_line (Passed) | - | met |
| SC-003 fault put back makes SC-001 fail | n/a | plant C:/GIT/MidiGenesis-tmp/group-logs/g1/plant-4284-preview-old-route.log: "patch does not apply" at brief_readback.cpp:57 (plants-result.txt: APPLY_FAILED); T007's tick claims a red run at slot-6 145e9d7be1, but no log shows it | - | gap: plant not proven at this commit |
| SC-004 earlier song checks unchanged | as FR-005 | product guards passed | - | met |
| SC-005 research rows and guide | as FR-006/FR-007 | n/a | - | met |

Gaps: 1 (SC-003). No money, consent/egress or lost-work gap.
