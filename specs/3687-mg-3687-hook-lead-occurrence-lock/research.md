# Research: MG-3687 hook and lead occurrence lock

Backfilled 2026-12-18 under the owner's 12-17 rule. plan.md ("Research decisions", R1-R9) holds the decisions in
full; this file indexes them with the four 12-18 clarifications of spec.md. No code change.

## Design decisions (plan.md)

| Id | Decision | Rationale | Alternative rejected |
|---|---|---|---|
| R1 | Hooks are sidecar `logical_id` values (`mg.occurrence.id/1`); anchors link records the MG-3607 file sha256 and phrase ids | one notation shared with MG-3677 | locking by tick span (new notation, drifts under morphs) |
| R2 | A join occurrence whose `logical_before` is locked counts, whatever its kind | changed, trimmed, reverted and removed all alter the hook | counting only `changed` |
| R3 | lock-check takes an ordered chain of joins, each before = previous after, the first before = lock sidecar | midi ids are positional and shift between steps | one lineage over all step traces |
| R4 | The lead is validated against sidecar lane names; hooks must sit in it unless a named anchors phrase has role quote | phrase lanes are chart lane codes, sidecar lanes are track names; mapping would be a third notation | mapping lane codes to track names |
| R5 | Unchanged chart bytes carry the sidecar forward; changed bytes without a trace refuse `chart.lock.untraced` | the lock cannot vouch for an untraced change | passing untraced steps |
| R6 | The runner hook lives in chart_review.py; only `plan_scopes` gains a key | accept.py's rule hashes and `constants_sha256` stay the same | editing rule functions |
| R7 | Plan field `occurrence_lock` {path, sha256}, checked with the existing `ev.file_hash` helper | no hashing in Python (thin wrapper) | hashlib in the runner |
| R8 | Joins are recorded after each step and lane replace; one lock-check runs right before `runner.score` | a refused candidate is never scored | checking after scoring |
| R9 | The base sidecar is the review's base chart exported once per run with the runner's credit | a lock from another export fails as `chart.lock.stale` | trusting the lock's sidecar without rebuilding |

## Clarifications of 2026-12-18 (spec.md, reversible lead decisions)

| Question | Decision | Alternative |
|---|---|---|
| Lead lane naming | the sidecar row's `lane` (exported track name) | chart lane code |
| Which join occurrences change a lock | every one whose `logical_before` is locked; added notes have none | `changed` only |
| Plan pin | `occurrence_lock` {path, sha256}, path relative to the work folder or absolute | unpinned path |
| Base sidecar rebuild | the base chart with the review's credit via `midi-export --occurrences`; different bytes give `chart.lock.stale` | reuse a stored sidecar |
