# Research: MG-441 Energy curve

## R1 Plan curve against measured result (S062)

- **Decision**: Show the plan (section targets) and the measured curve together, and describe the gap per section.
- **Rationale**: Braga et al. (S062; abstract only) fit musical tension to a narrative arc. A target curve that generation tries to follow is an established way to structure algorithmic composition. MidiGenesis already stores per-section energy targets, and MG-245 realises per-bar energy targets, so showing the plan next to the measurement makes the gap inspectable.
- **Alternatives**: A single "score" for how well the music follows the plan. Rejected: the measurement is relative and an estimate (constitution VI).

## R2 Human control over regeneration (S310)

- **Decision**: Editing a target never generates. Generation follows only an explicit request.
- **Rationale**: Amershi et al.'s guidelines (S310) call for efficient correction and invocation, and for the user to keep control over when the system acts. A target edit is a cheap, reversible correction of the plan. Regenerating notes is a heavier action that the user starts.
- **Alternatives**: Automatic regeneration on target change. Rejected: it would surprise the user and violate the acceptance gate.

## R3 One measurement

- **Decision**: Reuse the MG-276 per-bar energy measurement. Do not add a second measure.
- **Alternatives**: The MG-245 component model (density, dynamics, register). Not used: it needs a register and a grid, and a second number for "energy" would confuse users. It remains the generator's internal model.
