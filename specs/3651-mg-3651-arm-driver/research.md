# Research: MG-3651

- Decision: Python entry `arm.py` in the experiment package. Rationale: the arm runs experiment.run in-process and reuses
  coverage.merge; the ledger scope is the experiment pipeline. Alternative: a C++ `studio` command (rejected: the
  experiment runner itself is Python today; porting it is outside this feature).
- Decision: reach it through `midigenesis experiment arm`. Rationale: the CLI already forwards `experiment` to
  experiment.py; a first-argument forwarder needs no C++ change. Alternative: a separate CLI verb (rejected: C++ change).
- Decision: group receipts by (parent_sha256, lead). Rationale: coverage.merge refuses mixed parents; titles are separate
  parents, steps share one. Alternative: one merged receipt (impossible across parents).
- Decision: started items resume through experiment.run's own resume. Rationale: offline, no send, the workspace pins the
  plan. Alternative: mark them uncertain (needed only where a provider send exists: MG-3656).
- Decision: arm label = fingerprint of the identity; declaration pinned by fingerprint. Rationale: any change is a new
  arm (never pooled).
