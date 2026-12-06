# Research: Engine, analyzer and export metamorphic suite (MG-715)

## Decision 1: engine inputs
- Decision: run each enabled registry engine on `catalogFixtureInput(info)` with `catalogFixtureContext()` and seed
  `kCatalogFixtureSeed` through `GeneratorRegistry::run`; the transposed run moves the key tonic, every chord (root,
  bass, pitch classes, symbol re-spelled from the parsed chord) and the requested range by k.
- Rationale: the catalog fixture is the documented standard input (MG-059); moving the range keeps a key-relative
  engine's register choice comparable (Segura et al. 2016, doi:10.1109/TSE.2016.2532875: a relation states the input
  change and the expected output change).
- Alternatives: random contexts per engine (harness style) - rejected: one fixed input makes the verdict table stable
  and reviewable; the MG-711 harness already covers random generation for metrics.

## Decision 2: transposition values
- Decision: k = +3 and -5 (engines and analyzers).
- Rationale: one up, one down, neither an octave nor a tritone multiple, so pitch-class collisions between the two keys
  are unlikely to hide a fault.

## Decision 3: analyzer expectations
- Decision: key estimate equivariant (tonic + k, same scale; tie and undefined preserved), invariant under time_shift;
  span labels per bar in the original notes-only key (key + k after transposition) equivariant (root + k, same roman
  and status) and shifted with the bars; segments invariant under transposition and shifted with the bars; motif finder
  occurrences (start tick, type) invariant under transposition and shifted by the shift ticks.
- Rationale: these are the R6-136 component-class expectations (Key and PitchAbsolute equivariant "+k", OnsetTicks
  equivariant under time_shift).
- Alternatives: comparing whole JSON outputs - rejected: they carry scores and coverage figures that are not part of
  the declared expectation; comparing the decision fields keeps the counterexamples short.

## Decision 4: export round trip
- Decision: export with `compositionToSmf` (current version) and `writeSmf`, read back with `readSmf` and
  `smfToComposition`; compare per track: channel, and the note list (start, duration, pitch, velocity).
- Rationale: the experiments move songs as SMF; channel and order must be the only differences.

## Decision 5: recorded verdicts and updates
- Decision: canonical JSON per suite next to its check; compare exactly; `--write` rewrites it. A planted altered copy
  (one verdict flipped in memory) must be refused, so the comparison itself is tested (SC-003).
- Rationale: makes failing verdicts visible in review instead of hidden by a skip list.
