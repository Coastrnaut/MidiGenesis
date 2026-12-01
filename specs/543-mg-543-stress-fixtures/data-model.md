# Data model: MG-543 Stress fixtures

| Entity | Fields | Rules |
|---|---|---|
| StressCase | name, seed, notes, bars | names unique: song160 (543001, 7,000, 160), notes100k (543100, 100,000, 160), notes1m (543999, 1,000,000, 160) |
| Track counts | 7 counts | count[i] = floor(notes x w[i] / 100) for i < 6, last = notes - sum; w = 30, 8, 20, 10, 5, 12, 15 |
| Fingerprint | 64 hex | SHA-256 content hash of the canonical listing (IDs excluded) |
| Bounds | 1..2,000,000 notes (>= 7), 1..1,000 bars | refused with stress.notes / stress.bars before allocation |
