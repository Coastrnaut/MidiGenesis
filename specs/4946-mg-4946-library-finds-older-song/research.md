# Research: MG-4946

## R1. How an older song is read
- **Decision**: one query on the tables that every format since the first has, on a connection that cannot write.
- **Rationale**: one query sees one state of the file; the needed columns stand in the first format's schema.
- **Alternatives considered**: upgrading a temporary copy. It costs a copy of the whole song for each look at the library.

## R2. What counts as an older song here
- **Decision**: the normal open refuses it as "needs an upgrade", and its format lies between 1 and the one before this program's.
- **Rationale**: MG-4909 uses the same rule.

## R3. Damage
- **Decision**: no check for damage beyond what the query needs.
- **Rationale**: the library doesn't check songs of the current format either; `health` and `validate` do.
