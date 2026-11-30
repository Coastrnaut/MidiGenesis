# Data model: MG-235

- **Pulse**: P = beat, or 3 beats for numerator 6/9/12 over 8; half pulse H = P / 2; np pulses per bar; even/odd pulse index within the bar.
- **Zones**: mid = low + floor((high - low) / 2); low zone [low, mid), high zone [mid, high].
- **Stroke**: simultaneous notes with distinct pitches: low note, octave (p, p + 12), or chord (3-4 consecutive high-zone chord tones).
- **Ostinato figure**: onset offsets (multiples of H, including 0) with chord-tone indices; growth order of the remaining slots.
- **Errors**: `accompaniment.infeasible`, `accompaniment.unknown_strategy`.
