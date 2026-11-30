# Research: MG-154 Arrangement language

## R-154-1 Channel conventions
- **Decision**: drums/percussion on MIDI channel 10; others fill 1..16 except 10.
- **Rationale**: General MIDI percussion channel convention (MIDI Manufacturers Association, General MIDI Level 1 specification); matches `mg::kPercussionChannel`.

## R-154-2 Instruments and programs
- **Decision**: instruments only from the existing MG-030 catalog; programs from it.
- **Rationale**: one catalog for range checks and program numbers; no new data.

## R-154-3 Energy curves
- **Decision**: piecewise-linear per section (start/end values).
- **Rationale**: sections are the unit of arrangement contrast (verse/chorus energy ramps are standard arrangement practice); linear ramps are exact to state and test; richer curve shapes can be added later as optional fields.
- **Alternatives**: global breakpoint curves (rejected for now: duplicates section structure).

## R-154-4 Section-specific strategies
- **Decision**: overrides per section on a track, merged over track defaults and validated against the strategy registry.
- **Rationale**: keeps one registry of engines and parameter contracts (MG-150); no new strategy names.

Provenance: conventional arrangement practice and the GM specification; no novel technique claimed; no external code or data used.
