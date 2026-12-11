# Data model: MG-1060

## ProposalSet
- members: ordered list of (id: ProposalId 1.., proposal: ScopedProposal, seed: uint64 given to add, state).
- state: `pending` -> `rejected` (reject, rejectAll) | `accepted` (accept) ; on accept every other `pending` -> `stale`.
- Invariants: at most one `accepted`; `rejected`, `stale`, `accepted` are final.

## StudyEligibility
- eligible: bool; reason: "" | `imported_without_rights`.
- Inputs: metadata `source` (`smf-import` marks an import), `source.rights` (`owned-shareable` set only by a person).

## Lineage (read from the workspace)
- A (base), B (accepted, base A), U (undo, metadata target A); redo R (content = B).
