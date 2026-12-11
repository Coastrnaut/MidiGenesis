# Research: RP-229

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

No open unknowns. Decisions:

## R1. Status stays in the ledger

- Decision: Rows hold names only.
- Rationale: follows the spec's clarifications and steer.md 11.10.
- Alternatives considered: Copying pass or fail into the mapping file (two sources of truth).

## R2. Every tenth row is checked

- Decision: Fixed order, rounded up.
- Rationale: follows the spec's clarifications and steer.md 11.10.
- Alternatives considered: Random sample (harder for a reader to repeat).

## R3. No label changes

- Decision: Name tests as registered.
- Rationale: follows the spec's clarifications and steer.md 11.10.
- Alternatives considered: Adding requirement labels to tests (steer 11.10 Q4 says no mandatory label change).

## R4. Parked status

- Decision: write the spec now, run nothing until rc.2 and Wave 0.
- Rationale: owner 2026-12-10 18:11 and 18:19 EST.
- Alternatives considered: drafting outputs now (rejected: the owner parked the documentation system).
