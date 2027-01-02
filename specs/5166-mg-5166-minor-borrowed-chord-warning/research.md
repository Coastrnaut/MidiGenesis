# Research: MG-5166

- `src/theory/harmony.cpp`, `romanToChord`: root = tonic + scale degree + accidental. In minor the scale is natural minor, so `bVI` in D minor is Bb - 1 = A. In D major it is B - 1 = Bb.
- `tests/unit/test_theory.cpp` pins `bVII` in C major only. No stored plan in `tests/fixtures` uses a flat numeral in minor; the album's `04_first_light` is in G major.
- Two practices exist: numerals counted from major (then `bVI` is right) and from the key (then `VI`). The program uses the second, and accepts the first without a word.
- Decision: warn. Alternative: read `bVI` as `VI` in minor. Rejected here: compiled again, a plan that exists would give other notes; that is a language version.
- The song planner's own prompt (`src/orchestration/prompt_kit.cpp`, the song-spec example) shows `i | bVI | III | bVII` with `D_MINOR`. Prompt texts are versioned; not changed here, named in the handover.
