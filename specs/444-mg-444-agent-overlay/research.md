# Research: MG-444 Agent overlay

## R1 Counts and states, not invented progress (S622)

- **Decision**: Show stored status words and exact counts ("3 of 5 proposals staged", "+4 -1 ~2 notes"); never a percentage or time estimate.
- **Rationale**: Sherwin (NN/g, S622) notes that inaccurate progress estimates damage credibility and that a step count such as "3 of 50" lets users judge progress even when step times vary. Agent work here has no measured duration, so any percentage would be invented.
- **Alternatives**: A per-task progress bar (rejected: no measured basis; violates the acceptance gate).

## R2 Make clear what the system did and where (S310)

- **Decision**: Each cell names the real proposal/candidate ids and roles that touch it; selecting a cell lists them.
- **Rationale**: Amershi et al. (S310) - make clear what the system can do and why it did what it did; support efficient inspection and correction.
- **Alternatives**: A single global list without placement (rejected: the acceptance needs track/section cells).

## R3 Diff by stable ids

- **Decision**: Compare candidates with the main head by stable track and note ids (the same identities the workspace uses for locks and merges).
- **Alternatives**: Positional diff (rejected: moves would appear as add+remove).
