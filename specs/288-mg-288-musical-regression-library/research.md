# Research: MG-288 Musical regression library

## Decision 1: pins in versioned text files, contrasts in code

- **Decision**: Values that describe current behaviour (MIDI hashes, metric values, counts) are pinned in `library_vN.txt`. Relations that encode a musical justification (contrast direction and margin, exception outcomes) live in code next to their written reason and are never re-pinned.
- **Rationale**: A behaviour change must be re-pinnable with a recorded reason; a metric losing sensitivity must not be.
- **Alternatives**: one JSON golden file (re-pin would silently weaken contrasts); per-case files (noisy diffs).

## Decision 2: reuse existing pins by reference

- **Decision**: Generator cases name (preset, seed) and read the expected hash and notes-by-role from `docs/benchmarks/round1-baseline.json` at check time.
- **Rationale**: "never change an existing pinned hash"; a second copy could drift.
- **Alternatives**: copying the hash into the pin file (two sources of truth).

## Decision 3: reuse metric reference fixtures

- **Decision**: The good reference for harmony, repetition and empty-track contrasts is `fxCMajorSong` (MG-257); helpers `fxBase`, `fxTrack`, `fxNote` build the new cases.
- **Rationale**: an existing, oracle-checked fixture; the new cases differ from it in exactly one planted property.

## Decision 4: tolerance

- **Decision**: metric values printed with 9 decimals and compared with absolute tolerance 1e-9; integers and hashes exact.
- **Rationale**: Debug and Release use the same IEEE operations under MSVC /fp:precise; 1e-9 absorbs printing round-off only.

## Decision 5: justification sources

- **Decision**: contrast reasons reference the definitions in the metric registry; part-writing expectations reference S002 (Huron 2001), voice-leading distance S014 (Tymoczko 2006), syncopation/timing S022. No new external source; `feature_map` already records MG-288 as needing none.

## Decision 6: exception mechanisms covered

- Declared chord tensions (`analysis.tensions`, MG-260), declared style (`analysis.style` / `interpretMetric`, MG-261), declared swing (`analysis.swing`, MG-263). These are the three documented intentional-exception mechanisms of the registry.
