# Research: MG-2633

## R1 Locator unit
- Decision: exact consecutive-interval runs between MG-687 voice lines; rhythm ignored; transposition invariant.
- Rationale: the inner-voice planting (MG-675 inner_voice) keeps pitches and moves the line into an inner voice; the voice lines expose it. Interval equality matches the screen's transposition invariance.
- Alternatives: reuse the top-mode shared-run code (works on top lines only, misses inner voices); approximate runs (would need a tolerance calibration not available).

## R2 Minimum
- Decision: 6 notes (kScreenRunMinNotes, MG-1243), no beat minimum (rhythm ignored by the locator).
