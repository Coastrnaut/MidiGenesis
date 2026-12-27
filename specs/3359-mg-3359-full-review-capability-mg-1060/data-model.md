# Data Model: MG-3359

- AcceptancePart: candidate (revision id), candidateHash, selection (MG-508 AcceptanceSelection).
- CombinedPreview: target, parts (per-part SelectivePreview), problems (Overlap, Conflict with part index), proposed envelope, currentToken, targetId, previewHash, diff. safe() = no problems and every part safe.
- Limits: 1..8 parts; rationale at most 2000 bytes.
- Stored: one revision (kind approval, one parent) and one Approve decision. No new stored fields.
