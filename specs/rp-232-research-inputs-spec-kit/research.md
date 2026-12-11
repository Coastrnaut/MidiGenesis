# Research: RP-232

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

No open unknowns. Decisions:

## R1. Two parts

- Decision: Inventory after rc.2 and Wave 0; review only after X06 and the owner amendment.
- Rationale: follows the spec's clarifications and steer.md 11.10.
- Alternatives considered: One combined start (would wait on X06 for the inventory too).

## R2. Hashes from git

- Decision: Read the blob hash for the pinned commit and path.
- Rationale: follows the spec's clarifications and steer.md 11.10.
- Alternatives considered: Hashing files by hand (error-prone).

## R3. Read only

- Decision: Never edit the registration list, delete folders or tag.
- Rationale: follows the spec's clarifications and steer.md 11.10.
- Alternatives considered: Research cleaning up stale pins itself.

## R4. Parked status

- Decision: write the spec now, run nothing until rc.2 and Wave 0.
- Rationale: owner 2026-12-10 18:11 and 18:19 EST.
- Alternatives considered: drafting outputs now (rejected: the owner parked the documentation system).
