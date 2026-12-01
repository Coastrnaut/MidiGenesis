# Research notes: MG-543 Stress fixtures

Sources: S752, S753 (new). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S752 LoC Standard MIDI File description | SMF wraps MIDI sequence data: header chunk, track chunks, meta-events | Writing cases as SMF makes them usable elsewhere; re-import proves counts survive | Generator only; MusicXML; project JSON | `core.stress_fixtures`, `perf.stress_fixture_tool_write` |
| S753 O'Neill, PCG report | Plain LCGs are fast but statistically weak; PCG permutes LCG output | Fixtures need reproducibility, not statistical quality; keep the MG-430 LCG and pin output by fingerprint | PCG, mt19937; stored files | `core.stress_fixtures` (recorded fingerprints) |

## Catalogue

| Case | Seed | Notes | Bars | Per-track (drums, bass, piano, lead, pad, strings, arpeggio) | Fingerprint (first 12) |
|---|---:|---:|---:|---|---|
| song160 | 543001 | 7,000 | 160 | 2,100 / 560 / 1,400 / 700 / 350 / 840 / 1,050 | 88ba3e636330 |
| notes100k | 543100 | 100,000 | 160 | 30,000 / 8,000 / 20,000 / 10,000 / 5,000 / 12,000 / 15,000 | d5a4f255fde9 |
| notes1m | 543999 | 1,000,000 | 160 | 300,000 / 80,000 / 200,000 / 100,000 / 50,000 / 120,000 / 150,000 | 484323dc2241 |

Bounds: 7..2,000,000 notes and 1..1,000 bars, refused before allocation (`stress.notes`, `stress.bars`); note storage
reserved exactly (capacity = count).

## Provenance

Every note comes from a seeded linear congruential sequence and per-track pitch/length ranges written in
`src/pianoroll/stress.cpp`. The generator reads no file, corpus, melody or rhythm table; it does not imitate any
song or artist. The content is random test data, not music offered as composition, and no quality claim is made.

## Measured on this host (`.autonomy/evidence/MG-543/measure.log`, Release, CPU load 0.50 before / 0.73 after)

| Case | Creation p50 / max (5 runs) | Note storage | Process peak working set after the case |
|---|---|---|---|
| song160 | 0.6 / 0.7 ms | 0.5 MiB | 4.9 MiB |
| notes100k | 9.0 / 9.3 ms | 6.9 MiB | 14.4 MiB |
| notes1m | 146.8 / 173.2 ms | 68.7 MiB | 106.1 MiB |

SMF round trip (check, Release): notes100k 800,311 bytes, notes1m 8,000,240 bytes; per-channel counts identical,
no unmatched note-offs or dangling note-ons.

## Limits

- Host: Intel Core i9-14900K, 32 threads, shared with concurrent builds (load recorded). The peak working set is the
  process peak after creating that case (cases run smallest first), not an isolated per-case peak.
- Overlapping same-pitch notes exist in the random content; the SMF reader pairs them without loss here, but other
  tools may pair overlapping notes differently.
