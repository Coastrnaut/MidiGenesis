# Data Model: MG-1108

- **Swell** (per four-bar onset when `rng.chance(swells)`): root pitch `base` (chord root or key tonic, placed one
  octave above the register floor), fifth `base + 7`, optional third `base + 12 + t`, duration to bar + 4 (clipped to
  the cell end), velocity `40 + noise * 30`. Notes above the register are dropped as before.
- **Third choice t** (no random draw):
  1. a chord sounds and its pitch classes contain `root + 4` → 4; else contain `root + 3` → 3;
  2. else the key scale contains `(root + 4)` relative to the key tonic → 4; else `(root + 3)` → 3;
  3. else none (the swell has root and fifth only).
- **Key report** (existing, MG-889): `declared`, stored key, `notes_only` {key, mode}, 12-entry duration-weighted
  `pc_histogram`.
