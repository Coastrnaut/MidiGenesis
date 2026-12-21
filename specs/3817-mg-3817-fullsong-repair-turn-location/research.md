# Research: full-song repair turn names the failing place

No outside source was needed; the points come from the code of MG-1144 and MG-3820 and from the research ruling of 2026-12-21.

## R1 Where the turn is built

- **Decision**: in `windowRequestText`, the one function that makes the repair turn for every arm.
- **Rationale**: one place gives equal bytes in every arm without a comparison at run time.
- **Alternatives considered**: a separate extra turn as in arm P+. Rejected: it would change the number of turns.

## R2 Wording

- **Decision**: the MG-3820 line, followed by the window's place when section, track, bar or beat is missing.
- **Rationale**: the model sees the same words for the same mistake; nothing is guessed about the entry.
- **Alternatives considered**: structured fields per issue. Rejected: a second format for the same facts.

## R3 No cut

- **Decision**: all issues the check keeps (at most 64).
- **Rationale**: the acceptance says every issue, and the codes in the same turn are not cut either.
- **Alternatives considered**: the 20-line cut of the shared text. Rejected: issues 21 and later would have no place.

## R4 The previous answer

- **Decision**: not repeated.
- **Rationale**: not in the acceptance, and it would lengthen every repair turn. The entry number in the line helps only a model
  that still has its answer, which is why bar, beat and track are given too.
