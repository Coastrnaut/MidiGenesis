# Research: MG-513 Tempo and meter playback

Sources (notes in docs/round3/research/mg-513-tempo-and-meter-playback.md):

- S481 Ableton Live 12 manual, 6.3 (position fields as bars.beats.sixteenths) and 6.5 (time signature changes anywhere, fragmentary bars).
- S085 RP-001 Standard MIDI Files specification download page (bibliographic level only; the member PDF was not fetched). The existing MG-011 map already stores the SMF representation: integer microseconds per quarter note at a tick, and stepwise tempo.

## Decision 1: Exact rational microseconds

- **Decision**: Use an int64 numerator over the PPQ, with checked arithmetic.
- **Rationale**: MIDI tempo is an integer µs per quarter, so every tick time is a rational with denominator PPQ. Exactness needs no big integers inside the render bound.
- **Alternatives**: long double (rejected: still inexact); a big-integer library (rejected: a dependency, and unnecessary at the bound).

## Decision 2: Keep the existing double functions

- **Decision**: Leave the existing functions unchanged and bound their error by a test.
- **Rationale**: The render, MIDI and regression fixture hashes depend on them (FR-005).
- **Alternatives**: Switch the render to the exact path (rejected: changes outputs without a musical benefit beyond 1 sample).

## Decision 3: Position display

- **Decision**: `bar.beat.tick` with bar and beat 1-based and tick 0-based. The beat is the meter's denominator note.
- **Alternatives**: bars.beats.sixteenths like Live (rejected: sixteenths lose ticks and are ill-defined in 7/8 at some PPQ values).

## Decision 4: Independent oracle

- **Decision**: Python `fractions`, written separately from the C++ code. It recomputes every expected value of the fixture and fails on any mismatch, including the fixture's own expectations.
