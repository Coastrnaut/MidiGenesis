# Research: harmonicity dial

## R1 Which knob
- Decision: the chord-tone weight of `chord_tone_weighted` (1..16, default 4).
- Rationale: the engine's choice is literally a chord-tone weighting, so the dial maps directly onto the measured share;
  the default reproduces the 4:1 of every stored song.
- Alternatives: a post-generation snap on all lead engines (changes engines' character; more surface; rejected as larger
  than the AC needs).

## R2 Test design
- Decision: per seed 16 > 1; pooled 1 < 4 < 16 over seeds 1..5; default equals 4; range 1..16 enforced by the registry.
- Rationale: a seeded weighted choice is monotone in expectation, not per draw; pooled checks test the direction honestly.
