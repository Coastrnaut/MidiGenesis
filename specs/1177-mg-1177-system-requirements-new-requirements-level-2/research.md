# Research: System requirements

## R1. Reading obligations
- Decision: a read-only docs command step reads `spec.md` and `amendments/*.md` through git at a pinned commit and keeps
  lines starting with `- **FR-` or `- **SC-`.
- Rationale: the Spec Kit template writes every requirement and success criterion that way; reading through git avoids
  working-tree edits and pins the bytes (steer 11.8.3 spec retirement protocol).
- Alternatives: reading the working tree (unpinned); a Sphinx-Needs import of all specs (rejected in 11.10 Q3 option C,
  bulk publication).

## R2. Four dispositions
- Decision: `carried`, `merged`, `limitation`, `retired`.
- Rationale: covers DV-07 note 7 (unimplemented, blocked, negative, privacy, performance and limitation items all get one).
  "Superseded" is expressed by `merged` or by a later `supersedes` link between `req` records.

## R3. Signers and protected rows
- Decision: `owner` or `lead`; rows marked `protected` (privacy, security, consent, credentials, spend) need `owner`.
- Rationale: CLAUDE.md treats those as owner-level rules; a lead cannot silently drop them.

## R4. Copied acceptance check
- Decision: equality after lower-casing and joining spaces; near-copies left to review.
- Rationale: simple, explainable, no guessing; DOC-V3 asks for an independent acceptance, not a reformatted copy.

## R5. Orphans
- Decision: `orphan` covers a system `req` without `derives_from` and a need with neither link nor "none yet".
- Rationale: matches the drafted acceptance "needs check finds 0 orphans".
