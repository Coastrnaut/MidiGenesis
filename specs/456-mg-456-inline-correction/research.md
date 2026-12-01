# Research: MG-456 Inline correction

Sources: S814 (new, W3C PROV-DM: Derivation and Revision), S811 (Live 12 MIDI Tools, registered: transformations act
on selected notes).

## Decision: a correction is a new entity derived from the parent (wasRevisionOf), never an update in place
- Rationale: S814 defines derivation as producing a new entity from a pre-existing one and revision as a derivation
  whose result is a revised version of the original; recording parent -> child links keeps both and their lineage.
- Alternatives: overwrite the candidate (rejected: acceptance forbids it; loses the original); copy without a link
  (rejected: no lineage).

## Decision: the correction must stay inside its instruction and inside the task
- Rationale: two scopes apply: what the person asked (instruction on the parent's music) and what the task may change
  (its bars and tracks); both are checked with the existing checker, so locks are enforced once, the same way.

## Decision: an idempotent repeat but no duplicate candidates
- Rationale: MG-363 storage is idempotent per result; a correction leading to an existing candidate would otherwise
  link a child back to an ancestor (a cycle).
