# MG-513 Tempo and meter playback: research notes

This is a Round 3 research note. Its sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S481 and S085). S481 was read live on 2026-11-30 as a read-only page fetch, and its claims are paraphrased. S085 is the existing Round 2 entry, at bibliographic level only: the RP-001 PDF requires a member download, and it was neither fetched nor committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S481 | Ableton, Live 12 manual, ch. 6 | 6.3 "Transport and Playback", 6.5 "Time Signature Changes" | The position fields show bars, beats and sixteenths. Time signature markers may sit anywhere and can create fragmentary bars. | Musicians orient by bar and beat, so the transport reports `bar.beat.tick` from the exact map. MidiGenesis keeps meter changes on bar boundaries (MG-011), which is a documented difference. | Seconds only (rejected: under variable tempo it does not tell where you are musically). Bars.beats.sixteenths (rejected: drops ticks and is ambiguous in odd meters). | `test_tempo_position`, `test_transport_service` musicalPositionFollowsMap |
| S085 | MIDI Association, RP-001 download page | bibliographic record only | This is the page offering the SMF specification. Technical clauses were not verified from the PDF. | The existing MG-011 map already stores the SMF tempo representation (integer µs per quarter note, stepwise), so exact time is a rational with denominator PPQ. | Floating-point accumulation only (rejected: not exact). Tempo ramps (rejected: SMF tempo is stepwise; out of scope). | `oracle.tempo_map` (independent exact-fraction recomputation) |

Method: the reference fixture `tests/fixtures/tempo_map/reference_v1.json` (5 cases, 35 probes, 18 inverse probes) was produced with a scratch calculation that accumulates time one tick at a time. That is deliberately a different algorithm from the oracle's segment sums. The key probes (for example 1440 ticks → 2 000 000 µs, and tick 2650 → `2.4.10` in 4/4 then 7/8) were also checked by hand. The committed oracle recomputes every value independently.

Limitations: the onset check (`renderOnsetFollowsTempoMap`) is offline-buffer evidence. It is not listening or speaker evidence, which remains owner-pending.
