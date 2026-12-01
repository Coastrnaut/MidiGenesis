# Research: MG-380 Named versions

Sources S655 (git-tag) and S657 (git-check-ref-format) are registered in docs/research/sources.json and
docs/research/source-register.md; Round 3 note: docs/round3/research/mg-380-named-versions.md.

## Decision 1: A name points at one immutable version and never moves silently

- **Decision**: Record the version id and its content hash; refuse reuse of an active name; moving a name = remove
  then name (both recorded).
- **Rationale**: Git tags name a specific object and the manual advises against moving tags others have seen (S655).
- **Alternatives considered**: Labels following a branch head (meaning changes silently).

## Decision 2: Name rules for musicians

- **Decision**: Trimmed, 1..128 bytes, valid UTF-8, no control characters; spaces and non-ASCII letters allowed;
  uniqueness ignores ASCII case.
- **Rationale**: Git ref rules (S657) exclude control characters and confusable syntax because refs are paths and
  revision syntax; version names are labels only, so only the control-character and length parts carry over.
- **Alternatives considered**: Git rules verbatim (forbid spaces); no rules (invisible duplicates).

## Decision 3: Append-only events keyed by the workspace

- **Decision**: `version.named` / `version.unnamed` events with subject = workspace id.
- **Rationale**: No migration; one indexed lookup; history keeps every naming decision.
