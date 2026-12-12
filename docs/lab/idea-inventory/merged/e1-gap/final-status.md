# E1 gap: final status (2026-12-12, research)

Pin f91f77541. Gap = 263 paths without full credit in claude-e1-certificate.tsv (183 real gap + 80 no-credit paths line-covered by research parts receipts).

| Result | Paths |
|---|---|
| Text read in full (receipt-shard-1, -1b, -2, receipt-1c-job1..13; blob matched) | 136 |
| PNG viewed (receipt-media.tsv) | 22 |
| No-credit paths verified from parts receipts (same blob, continuous ranges, last unterminated line covered) | 76 |
| **Full, total** | **234** |
| MIDI: dump plus script parse only; partial under the Codex 11.7.127 standard (needs parse, musical inspection, caption review) | 24 |
| Backfill check failed, stays partial: archive/review-wave2/citation-health.json (1-14514/32402), paper/evidence-register.json (19048/19049, unterminated last line), paper/search-log.jsonl (1-1034/1398), paper/sources.json (1-11300/54493) | 4 |
| docs/lab/engineering/steer.md: research readers are blinded to it; its 127 lines go to the lead | 1 |
| **Not full, total** | **29** |

- ideas.tsv (round6) is full by union: 1-344 (job 1), 345-637 (job 2, read but marked partial), 638-688 (job 13).
- receipt-shard-4.tsv is an earlier stopped reader's partial output on the superseded gap-shard-4 list. It is kept as history and is not counted above.
- New asks found by the readers (about 688 + 82 + 51 + 13 + 6 GUI) still need classifying into the inventory.
