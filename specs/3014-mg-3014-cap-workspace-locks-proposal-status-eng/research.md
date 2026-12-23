# Research: MG-3014 proposal decision and change kind

## R1 Which comparison gives the change kind

- Decision: `ws::diffEnvelopes(base, candidate)` from MG-383 (version_diff.h), after `resolveVersionRef` for both sides.
- Rationale: it compares by stable note and track id, so a moved note is one change, and it already separates track fields (`TrackChange::fields`: channel, controls, engine, group, muted, name, program, role, solo) from note changes; it verifies stored content hashes.
- Alternatives: comparing note counts (misses edits that keep the count); hashing tracks (cannot tell sound from notes).

## R2 Which track fields are "sound"

- Decision: channel, controls, engine, group, muted, program, solo. `name` and `role` are "other".
- Rationale: these change how existing notes sound, not which notes play. A rename is cosmetic (spec clarification).
- Alternatives: counting `role` as sound (it is a label, not sound).

## R3 Which base

- Decision: the record's `base_revision`; if empty, the candidate's first parent from `revisionMetadata(candidate).baseRevision`; if neither exists, "unknown" with reason "no base version".
- Rationale: the record names what the role run started from (MG-688); older records may lack it.

## R4 Where the field appears

- Decision: an additive `change` object on each proposal in `studio proposals list` and `show`; `state` keeps meaning the decision.
- Rationale: keeps every existing consumer working (FR-006); scripts filtering on `state` are unaffected.
- Alternatives: renaming `state` to `decision` (breaks consumers).

## R5 MCP

- Decision: no MCP read is added; none exists today (src/mcp has no proposal list tool).
