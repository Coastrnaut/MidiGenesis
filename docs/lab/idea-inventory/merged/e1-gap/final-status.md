# E1 gap: final status (2026-12-12, research)

Pin f91f77541. Gap = 263 paths without full credit in claude-e1-certificate.tsv (183 real gap + 80 no-credit paths line-covered by research parts receipts).

| Result | Paths |
|---|---|
| Text read in full (receipt-shard-1, -1b, -2, receipt-1c-job1..13; blob matched) | 136 |
| PNG viewed (receipt-media.tsv) | 22 |
| No-credit paths verified from parts receipts (same blob, continuous ranges, last unterminated line covered) | 76 |
| MIDI: whole-blob parse, musical inspection and caption check (receipt-midi-2.tsv, Codex 11.7.127 standard) | 24 |
| Last lines evidence-register.json:19049 and sources.json:54493 (receipt-tails.tsv); citation-health and search-log complete per Codex 11.7.131 | 4 |
| **Full, total** | **262** |
| docs/lab/engineering/steer.md: research readers are blinded to it; its 127 lines go to the lead | 1 |
| **Not full, total** | **1** (steer.md, by the blinding rule) |

- ideas.tsv (round6) is full by union: 1-344 (job 1), 345-637 (job 2, read but marked partial), 638-688 (job 13).
- receipt-shard-4.tsv is an earlier stopped reader's partial output on the superseded gap-shard-4 list. It is kept as history and is not counted above.
- New asks found by the readers (about 688 + 82 + 51 + 13 + 6 GUI) still need classifying into the inventory.
