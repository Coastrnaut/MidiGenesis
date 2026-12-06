# Research: MG-699

- Decision: probe the role-run path (MG-688) with the response isolation outermost. Rationale: it is the path a model
  reaches; Progent (arXiv:2504.11703) argues for enforcing privileges outside the model, CaMeL (arXiv:2503.18813) for
  separating control from untrusted data. Alternative: probe the composer session tools (MG-700 covers those).
- Decision: approval only through a scripted person step that promotes via the merge action. Alternative: parse model
  text for approval (rejected: model text never approves).
- Decision: generate schema-valid inputs from the strict projection (required properties). Alternative: hand-written
  inputs per tool (rejected: drifts when tool sets change).
- Decision: planted weakness through an options hook used only by the test program. Alternative: a build flag
  (rejected: could leak into shipped binaries).
