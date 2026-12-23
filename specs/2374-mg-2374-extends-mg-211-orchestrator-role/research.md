# Research: MG-2374

## R1 Which strategies give a voiced pair on the fixture
- Decision: no strategy list is hard-coded; the judge filters. On a strings track `ot_octave_doubling` (MG-246) emits two
  notes an octave apart at every onset, so the fixture has at least one passing strategy; `ii_wind_thirds` gives thirds
  and sixths but winds instruments play one note, so they are refused for this style (FR-003).
- Alternatives: re-voicing candidate notes (no note-level transaction op exists; would change the change model).

## R2 Attempt budget
- Decision: max(4 x candidates, 2 x strategies) with a style; unchanged without.
- Rationale: rotation by seed could otherwise never reach the one passing strategy.

## R3 Where the style is recorded
- Decision: request and rationale only; the plan keeps the strategy as engine (clarification 1).

## R4 Ranking oracle
- Decision: the test recomputes median, separation (other foreground tracks' section-start notes), centrality and score from
  the candidate notes, the instrument range of `res.instrument` and the base song, then checks descending order.
