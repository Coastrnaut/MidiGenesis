# Research: MG-762

- Decision: per-step trace records for diagnosis (Cemri et al. 2025, doi:10.48550/arXiv.2503.13657: failure modes of
  multi-agent LLM systems are classified from execution traces). Alternative: final summary only (cannot locate a
  failing step).
- Decision: hash chain over sha256 of each record body (tamper evidence as in append-only audit logs); the existing
  MG-340 journal writes one store transaction per intent, so a kill leaves every finished record intact.
- Decision: promotion guard by capability: the loop never holds a main bridge and its only promote entry point
  refuses. Alternative: a runtime flag (could be switched on by mistake).
