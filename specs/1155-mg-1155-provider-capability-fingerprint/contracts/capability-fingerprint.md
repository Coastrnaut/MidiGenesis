# Contract: capability fingerprint and pre-send refusal

- `capabilityFingerprint(const CapabilityFacts&) -> std::string` returns `mg.capfp/1:<hex>`; pure, no I/O.
- `checkRequestAgainstFacts(const CapabilityFacts&, const StructuredRequest&) -> std::optional<CapabilityRefusal>`; pure.
- Outer send layer: computes facts, checks, refuses before transport; never alters the request.
- Failure codes: `capability.unsupported`, `capability.unknown`, `capability.changed` (failure_kind `refused`), listed in
  the diagnostic registry.
- Audit field `capability_fingerprint` added to `kAuditRecordFields` and the "Recorded fields" list of
  docs/guides/privacy-security.md.
- Test `ai.capability_fingerprint` ends with `capability_fingerprint: OK cases=<n>`.
