# Research: locked notes across a metre change

## R1 Which reader

- **Decision**: `mg_oracle_smf --tuples` (MG-1037).
- **Rationale**: it lists track, pitch, start, length and velocity and links no product code.
- **Alternatives considered**: `mg_oracle_lock` (MG-1102). It gives counts, and this feature must name the note.

## R2 Which edit path

- **Decision**: commit every edit through the workspace.
- **Rationale**: only there are all lock kinds checked for every kind of edit; the plain note functions know note and track locks.
- **Alternatives considered**: calling the note functions only. Rejected: range and section locks would not be tested.

## R3 Where the expected notes come from

- **Decision**: a hand-written table with ticks worked out from 1920 ticks for a 4/4 bar and 1680 for a 7/8 bar.
- **Rationale**: a table made by the product would repeat a product mistake in placing bars.
- **Alternatives considered**: comparing before with after only. Rejected as the only check: a wrong lock range would not show.
