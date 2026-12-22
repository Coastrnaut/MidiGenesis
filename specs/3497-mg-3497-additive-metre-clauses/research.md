# Research: MG-3497

## R1 Hat density apart from the unit

- Decision: `hatsPerUnit` 1..4 dividing the unit; 1 is the MG-1065 pattern.
- Rationale: AC-2 asks for the fineness of the beat and the number of hits per drum to be set apart.
- Alternatives: a finer unit (would move kicks and snares).

## R2 Counts from the notes

- Decision: count kicks, kick accents, snares, hats and hat accents from the written notes, never from the request.
- Rationale: AC-2 "read from the notes".

## R3 Hats rewritten alone

- Decision: `rewriteAdditiveHats` replaces only hat notes in the span; locked hats stay and block a new hat on their tick.
- Rationale: AC-3 keeps every kick and bass note.

## R4 Test runs

- Decision: run the six tests in the agent's targeted run (T007), not the owner's final test run.
- Rationale: clarification 2026-12-21; the gate reruns them.
