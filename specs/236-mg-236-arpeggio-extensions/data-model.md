# Data model: MG-236

- **Step**: s = beat / 4, or beat / 2 for numerator 6/9/12 over 8; N steps per bar; step k at t0 + k s.
- **Ladder**: sorted chord tones in [low, low + 23] (n = 2 x chord size for triads); low register [low, low + 11], high [low + 12, low + 23].
- **Pendulum state**: index, direction, top-skip flag, bottom-skip flag (each toggles at its turn).
- **Mask**: 8 booleans, mask[0] = true, 4-6 true.
- **Permutation**: order of the m low-register chord ranks.
- **Errors**: `arpeggio_ext.infeasible`, `arpeggio_ext.unknown_strategy`.
