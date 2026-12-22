# Research: MG-4147

- **Decision**: pass the draft through the existing `ChangeRequest.draftSource`. **Rationale**: MG-2887 validates it
  (approvals only), stores it with the draft's hash and reads "edited" back (service.cpp). **Alternatives**: a new event
  (rejected: duplicate record).
- **Decision**: the draft's role and model are read from the draft version's own metadata at display time. **Rationale**:
  the draft is an agent patch recording role and provider (MG-378); nothing new is stored. **Alternatives**: storing copies
  on the approval (rejected: schema change, duplicate truth).
- **Decision**: one optional parameter on `commitEnvelope` rather than a new bridge method. **Rationale**: the stored-candidate
  path already goes through it; other callers are unchanged by the default.
- **Decision**: "reopening with transcripts off" is tested by closing the studio document and attaching a new one to the same
  folder. **Rationale**: raw transcripts are opt-in and absent in the fixture; the fields come from version records only.
