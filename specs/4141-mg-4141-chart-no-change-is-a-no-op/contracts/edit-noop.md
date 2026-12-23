# Contract: edit results (chart-write, chart-morph, MCP chart.write, chart.morph)

| Case | source | unchanged | receipt hashes | register_overlaps | stderr (CLI) |
|------|--------|-----------|----------------|-------------------|--------------|
| final notes equal parent's | parent text | true | parent text, parent MIDI | absent | empty |
| notes change, new overlap | candidate | absent | candidate, candidate MIDI | [{lane, with, bars}] | `note: after this edit L shares its register with W in bar B[ and N more bar(s)]` |
| notes change, no new overlap | candidate | absent | candidate | absent | empty |

Refusals of request and parent (stale, scope, note fields, locked notes, protection) are as today in every case. A
real edit keeps `chart.write.overlap`, `chart.write.size` and `chart.write.identity`. Exit codes unchanged.
