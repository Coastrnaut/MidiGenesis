# Research: MG-3611 · F04 registration census

## R1. Historical list

- Decision: the committed fixture list tests/catalog/fixtures.json (292 IDs with version and fingerprint).
- Rationale: it is the public record each ID was published with, and catalog.cli_reachability already uses it.
- Alternatives considered: a list from an older tag (rejected: no tags; the fixture list is the maintained record).

## R2. Failure rule

- Decision: fail on removed or duplicate IDs; list additions and disabled IDs without failing.
- Rationale: takeover F04 "Duplicate identity fails validation"; ledger "additional IDs are listed separately".

## R3. Aliases

- Decision: no separate alias row; aliases surface as duplicates or removed-plus-added pairs (see spec Clarifications).
- Rationale: the registry refuses repeated IDs and MG-253's alias audit rejects identical behaviour under two IDs.

## R4. Persistent row

- Decision: the committed metadata snapshot (MG-3617) is the persistent per-ID record; the TSV report is regenerated.
- Rationale: one authority, no hand-kept copy.

## R5. Policy names

- Decision: every policy selector and action ID must be registered; the census fails otherwise.
- Rationale: a policy naming a missing strategy would make an F07 or F08 row unverifiable.
