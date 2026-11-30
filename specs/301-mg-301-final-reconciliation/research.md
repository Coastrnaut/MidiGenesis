# Research: MG-301 Final reconciliation

No new external literature is needed: the rules restate existing project invariants (ledger validator MG-006/MG-146,
baseline MG-137, quality gate MG-291). No new research source IDs are registered.

## D1 Source of plan IDs
- Decision: headings `#### MG-NNN — name` and table rows from `docs/archive/autocreator-round1.md` (001..136) and
  `docs/archive/autocreator-round2.md` (137..301). The root `autocreator.md` is the Round 3 plan since the owner's
  activation (docs/round3/migration.md) and is out of scope; Round 3 ledger records are reported, not reconciled.
- Rationale: the archives are the authoritative round-1 and round-2 plans.
- Alternatives: count every textual mention (rejected: IDs legitimately recur in dependencies and prose).

## D2 Staleness check without self-invalidation
- Decision: the report records the revision it describes; `check` pins history to that revision.
- Rationale: committing the report changes HEAD; pinning avoids a report that can never be current.
- Alternatives: no history in the report (rejected: FR-007 requires it).

## D3 Round-1 source revisions
- Decision: verify existence in history (`cat-file -e`) for round 1; ancestry of the pinned revision for round 2.
- Rationale: matches `ledger.py`; round-1 records are frozen and digest-protected by `baseline_check.py`.

## D4 Mock-as-real heuristic
- Decision: kind outside the real kinds, a path segment or kind containing mock/fake/simulated, or evidence JSON with
  a truthy `mock`/`is_mock`/`simulated` field or a `provider` value mock/fake/simulated.
- Rationale: matches the project's labelling of substitute libraries and mock providers.

## D5 Live CTest semantics
- Decision: the live test runs `verify` (errors fail, pending passes); staleness via explicit `check`.
- Rationale: parallel feature merges update the ledger; a stale-report test would break unrelated gates.
