# Research: MG-4847

## R1. What the word step does (read at 5403759da5)

`laneFor` in `src/analysis/must_sound.cpp` tries the exact name, then the first entry whose lower-cased name is a word of the lower-cased track name.
`silentNew`, `lengthCheck` and `absoluteSound` use it. `review_evidence.py` has the same rule in three places (`silent_new`, `velocity_receipts`, `length_check`).

- **Decision**: exact name, exact code, number; the same in both. **Rationale**: MG-4576 FR-009. **Alternative**: only exact names; then real maps with other words
  beside the number match nothing.

## R2. Where do codes come from?

- **Decision**: `chart::dialectInfo`, the reader's own table. `mg_core` already lets analysis read the chart tables (`analysis/factory_judge.h`). **Alternative**: a
  second table in the core; it would drift. The scripts keep a copy, because an oracle that asks the program isn't one.

## R3. The other dialect

- **Decision**: count exact track names per dialect, in the song and in the map; both known and different means not used. **Rationale**: 3 of 26 names are the same in both
  dialects (kick, cymbals, toms), so a majority is clear in every real map. **Alternative**: the factory's `--dialect`; the sound check has none.
- "Not used" gives every lane the state "unknown". In the relative check an unmapped key that the parent already plays counts as sounding, so the result could
  be "pass" with a wrong map. **Decision**: `keymap_unused` alone makes the status "pending".

## R4. Who else is touched?

- `match_compare` and `events compare` use `silentNew`: same rule, no code change.
- Test maps with FX for "23 FX hits" and Pad for "09 Pad" lived on the word step. They get the exact name.
- `resources/kit/keymaps/industrial-full5.json` has exact track names only: no change of results.
