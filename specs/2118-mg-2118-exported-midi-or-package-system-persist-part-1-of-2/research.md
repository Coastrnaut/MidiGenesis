# Research: MG-2118

## R1 Keeping a tuned note without a channel
- Decision: MTS real-time single-note tuning change on the part's channel, set before the note and restored after it.
- Rationale: it needs no extra channel; it is the standard way to tune single keys.
- Limitation: a receiver without MTS plays the key untuned; another note of the same key on that channel at the same time shares
  the tuning (both noted in the export report detail).
- Alternatives: dropping the note (today's silent loss), stealing a channel (changes other parts' sound).

## R2 Score marks from controllers
- Decision: wedges, pedal marks and tempo words, with the thresholds of the spec clarifications.
- Rationale: these are the notation equivalents notation programs read; other controllers stay listed.

## R3 Round trip
- Decision: tests first; the code changes only where a test fails.
- Rationale: expression edits (MG-424) already keep points outside their span, and the reader keeps CC events one by one.

## R4 AC-5
- Decision: already met by MG-1585; add the named test case only.
