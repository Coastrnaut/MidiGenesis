# Research: MG-3578

## R1 - Hash input
- Decision: hash a fixed-order text of every field but the approval; compositions enter as event hashes.
- Rationale: approving must not change the id; equal inputs give equal ids (FR-002).
- Alternatives: hashing the JSON of the whole record (rejected: JSON key order and approval would enter).

## R2 - Where approval writes
- Decision: the store returns the exact result; the caller commits it through StudioDocument::approve or the workspace.
- Rationale: one approval path (locks, base, undo history) stays in the workspace service (service.cpp compare-and-commit).

## R3 - Sibling rule
- Decision: siblings share a parent id. Root candidates (no parent) have no siblings.
- Alternatives: treating all roots of one base as siblings (rejected: unrelated proposals on one version must stay independent).
