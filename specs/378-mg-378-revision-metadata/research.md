# Research: MG-378 Revision metadata

Source S653 (W3C PROV-DM) is registered in docs/research/sources.json and docs/research/source-register.md; the Round
3 note is docs/round3/research/mg-378-revision-metadata.md.

## Decision 1: Separate attribution, activity and derivation

- **Decision**: Record who is responsible (author type + role), the operation (activity) and derivation (base version
  and hash, result hash, merge parents, restored target) as distinct fields.
- **Rationale**: PROV-DM distinguishes attribution, generation/activity and derivation, and agent types (person,
  software agent) (S653). Keeping them separate makes each machine-checkable.
- **Alternatives considered**: One free-text author string (not checkable).

## Decision 2: Provider is the software agent an agent role acted through

- **Decision**: Provider profile id and model label are optional, recorded only for agent proposals and approvals, and
  never as the author.
- **Rationale**: PROV-DM delegation: a software agent may act on behalf of another agent who keeps responsibility.
  Section 6 of autocreator.md: per-role provider selection with opaque profile ids.
- **Alternatives considered**: Store the provider transcript as provenance (rejected: optional, off by default, private).

## Decision 3: Storage in the commit event payload

- **Decision**: Extend the `revision.committed` event payload; no migration.
- **Rationale**: The event is already append-only, written in the same transaction and indexed by subject; concurrent
  agents own migrations 0006-0008.
- **Alternatives considered**: New table (migration; deferred until a query need exists).

## Decision 4: Derived metadata for earlier versions

- **Decision**: Versions without the marker are read as derived (record + recorded kind), flagged, provider unknown.
- **Rationale**: No history rewriting; attribution is still complete because author and kind were always recorded.
