# Data model: MG-246

- **Grid**: beat = ticksPerBeat(startBar); h = beat / 2; N = bar / h; beats per bar >= 2; bars x N <= 8192.
- **Ranks / bands**: sp = scale pitches in [low, high] (P >= 7 for span >= 12); band i of B = ranks floor(i P / B) .. floor((i + 1) P / B) - 1.
- **ot_register_partition**: B = 3; band 0: one note per bar, duration bar, velocity 72; band 1: one per beat, duration beat, velocity 80; band 2: one per half beat, duration h, velocity 92 (walk).
- **ot_timbral_handoff**: one note per half beat; even bars velocity 96 duration h, odd bars velocity 64 duration h / 2; first note of bar b > 0 = last pitch of bar b - 1; in-bar steps <= 2 ranks.
- **ot_octave_doubling**: upper pitch u in the scale and in [low + 12, high], lower u - 12; velocities 96 / 80; per beat one beat-long or two half-beat onsets.
- **ot_antiphonal**: g in {1, 2}; upper choir ranks floor(P / 2)..P-1 (velocity 92) when floor(b / g) is even, else lower choir 0..floor(P / 2) - 1 (velocity 76); two distinct pitches per beat, duration beat.
- **ot_sparse_to_dense**: B = 4; s(b) = floor(4 b / K); layers 0..s(b): layer 0 bar notes (70), layer 1 beat notes (78), layers 2 and 3 half-beat notes (86, 94).
- **ot_melody_foreground**: foreground velocity 100, legato, durations 1 or 2 half beats, scale pitches >= s0 + 5; background velocity 60, one per beat, highest chord tone (else scale pitch) in [s0, m - 3].
- **Errors**: `orch.infeasible`, `orch.budget`, `orch.unknown_strategy`.
