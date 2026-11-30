# Research: MG-151 Time and duration

## R-151-1 One timeline
- **Decision**: MGL produces the existing `mg::TimeMap`; no MGL-specific runtime timeline is stored in the score.
- **Rationale**: Constitution II (integer ticks, explicit tempo and meter maps) and MG-147 (no competing score model).

## R-151-2 Exactness over rounding
- **Decision**: positions and durations must land exactly on the PPQ grid; otherwise the plan is refused with a PPQ suggestion.
- **Rationale**: Silent rounding would break deterministic MIDI and the roundtrip acceptance. Tempo microsecond rounding is MIDI's own resolution and stays in `TimeMap::microsFromBpm`.

## R-151-3 Pickup representation
- **Decision**: score bar 0 carries a meter equal to the pickup length (e.g. 1/4); MGL bar numbers equal score bar numbers when a pickup exists.
- **Rationale**: `TimeMap` anchors meters at bar boundaries from tick 0; a short first bar is the standard SMF representation of an anacrusis (time signature event before bar 1).
- **Alternatives**: negative ticks (rejected: TimeMap/SMF require tick ≥ 0); offsetting all bars (rejected: breaks bar numbering).

## R-151-4 Beat unit
- **Decision**: beat = denominator note value (6/8 → six eighth-note beats).
- **Rationale**: matches `TimeMap::ticksPerBeat` and SMF time signatures; compound-meter "dotted beats" are a presentation concern.

## R-151-5 Tuplets
- **Decision**: tuplet ratio scales the written value (`A:N` → ×N/A); exact only when 4·PPQ·value is integral (PPQ 480 supports triplets, quintuplets need multiples of 5).

Sources: include/midigenesis/core/time.h, src/core/time.cpp, include/midigenesis/midi/smf.h, MG-147 contract §2.
