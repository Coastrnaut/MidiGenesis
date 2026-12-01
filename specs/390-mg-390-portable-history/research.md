# Research: MG-390 Portable history

Source S804 (git-bundle) is registered in docs/research/sources.json and docs/research/source-register.md; Round 3 note:
docs/round3/research/mg-390-portable-history.md. MG-347/MG-353 sources cover the consistent snapshot and the container.

## Decision 1: Carry the references with the objects and verify on arrival

- **Decision**: The manifest lists every branch head and every referenced object; import verifies the copy against it.
- **Rationale**: A Git bundle carries the references it moves together with the objects they need, and the receiver
  verifies that the bundle is complete before using it (S804).
- **Alternatives considered**: Rely on the database alone (no independent statement of what should arrive).

## Decision 2: Optional manifest section, no format break

- **Decision**: The history description is an optional member of the existing backup manifest; older manifests verify as
  before.
- **Rationale**: Keeps every existing backup and archive valid; readers ignore unknown members already.
- **Alternatives considered**: A new manifest schema version (would invalidate older readers for no gain).
