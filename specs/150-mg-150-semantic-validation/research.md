# Research: MG-150 Semantic validation

## R-150-1 Engine resolution
- **Decision**: resolve against `gen::GeneratorRegistry` (built-in catalogue by default, injectable).
- **Rationale**: autocreator.md §2 requires real registered IDs at runtime; the registry already validates parameters with `ParamSpec` min/max, so MGL reuses the same contract (no duplicated parameter tables).
- **Alternatives**: hard-coded ID list (rejected: drifts from the catalogue).

## R-150-2 Theory resolution
- **Decision**: keys via `theory::pitchClassFromName` + `theory::findScale`; chords via `theory::parseChordSymbol`.
- **Rationale**: single source of musical vocabulary; avoids a competing chord grammar.

## R-150-3 Cycle detection
- **Decision**: each node has ≤ 1 successor (functional graph), so an iterative colour walk is O(n) and needs no recursion.
- **Alternatives**: Tarjan SCC (unnecessary generality; recursive by default).

## R-150-4 Suggestions
- **Decision**: bounded Levenshtein (names ≤ 64 chars) over candidates of the same kind.
- **Rationale**: actionable diagnostics for typos (autocreator.md §2 "actionable errors").

## R-150-5 Ranges
- **Decision**: tempo 20..400 BPM (musical bound well inside MIDI's representable range), PPQ 24..9600 (common sequencer resolutions; TimeMap allows 1..32767), meter numerator 1..64 and denominator power of two ≤ 64 (TimeMap contract), channel 1..16 (human numbering, maps to 0..15), program 0..127 (GM), energy/tension/variation 0..1 (score `Section` targets).

Sources: include/midigenesis/generators/math.h, theory/theory.h, core/score.h, core/time.h.
