# Data model: MG-247

- **Grid**: beat = ticksPerBeat(bar); h = beat / 2; >= 2 beats per bar; <= 8192 half-beat steps.
- **Ranges**: piano 21-108; violin section 55-103; guitar 40-76 (tuning 40 45 50 55 59 64, frets 0-12); winds, brass = requested register. E = register ∩ range, span >= 12.
- **ii_piano_hands**: per beat, duration beat; LH velocity 70 (bass + optional chord tone in (bass, bass + 12]); RH velocity 88 (1-3 consecutive chord tones, span <= 12, above LH).
- **ii_string_divisi**: k_b in {1, 2, 3} per bar; per beat duration beat, velocity 84; top walk +-1 rank over scale pitches in [E.low + 12, E.high]; part j window [max(E.low + 6 (k_b - j), above - 12), above - 3].
- **ii_guitar_voicing**: per beat duration beat, velocity 80; >= 3 notes; fingerable (strings ascending, frets 0-12, fretted span <= 3); chord tones in E.
- **ii_wind_breath**: phrases L in {8, 10, 12, 14, 16} half beats + 1 half-beat rest; notes 1-2 half beats; |interval| <= 7; velocity 84, phrase-final 72.
- **ii_brass_call_response**: even bars call (upper half, velocity 100), odd bars response (lower half, velocity 80, same rhythm); bar line legato to bar end - h.
- **Errors**: `idiom.infeasible`, `idiom.budget`, `idiom.unknown_strategy`.
