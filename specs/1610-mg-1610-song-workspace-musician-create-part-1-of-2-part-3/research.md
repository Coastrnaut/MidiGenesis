# Research: MG-1610

- Decision: a new check, not an extension of workspace_service_check. Rationale: the ledger names its own test and the CAP-0223 tests each
  have one program; it also reads the stored metadata, which the older check does not. Alternative: add a slot to workspace_service_check
  (rejected: mixes RP-179 history with the CAP acceptance).
- Decision: read attribution through `revisionMetadata`. Rationale: it is the service's own record of author type and operation (MG-378).
  Alternative: parse events (rejected: internal format).
