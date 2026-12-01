# Research: MG-358 Task DAG

## Refuse cycles at insertion time

**Decision**: An edge that would close a cycle is refused when it is added, so the graph is never cyclic. The check is a reachability test: adding A needs B creates a cycle exactly when A is already reachable from B through prerequisites. The refusal message lists the path that would close.

**Rationale**: The graph is always executable, and the error names the user's mistake. An acyclic graph has a topological order, and Kahn's algorithm produces it deterministically when ties are broken by insertion order.

**Alternatives considered**:
- Detect cycles only at validation time. Rejected, because the plan could be stored broken.

## Readiness

**Decision**: A task is ready only when every prerequisite has succeeded.

**Rationale**: autocreator.md section 6 forbids invented progress, and building on unapproved or uncertain work would hide risk.

## Region-restricted precedence

**Decision**: A task depends on an earlier kind only when their regions overlap.

**Rationale**: The section 6 pipeline ("independent track/section tasks") allows sections to proceed in parallel. Song-wide foundation tasks overlap everything, so they are prerequisites of every section.

## Sources

No external sources. This is an internal contract built on autocreator.md section 6, so no source IDs are used.
