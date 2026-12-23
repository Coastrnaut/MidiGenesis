# Research: MG-2515

- **Decision**: a separate unit over the existing records instead of editing proposal_detail.cpp or revision_request.cpp.
  **Rationale**: those files belong to passed features (MG-455, MG-505) and are shared with other slots; the send preview text
  is new output, so a new function keeps old outputs byte-identical. **Alternative**: a field on RevisionPayload (rejected:
  changes a passed contract).
- **Decision**: "latest proposal of a role" = greatest createdAt, then greatest candidate hash, among the ProposalDetail values
  the caller passes. **Rationale**: deterministic; the caller already loads them for the studio.
- **Decision**: exact label compare (clarification 2); offline route gives no change line (nothing is sent).
