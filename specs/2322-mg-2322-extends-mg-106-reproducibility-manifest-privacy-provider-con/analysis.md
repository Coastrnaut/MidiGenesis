# Analysis: MG-2322

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | contract served_model `expected`, spec FR-002 | The requested model id was labelled `declared`, but FR-002 reserves `declared` for model metadata | `expected.basis` is `requested` for served_model only (contract, data model; fixed) |
| U1 | Underspecification | MEDIUM | T005 | "the audit's declared capabilities" did not say how a `ProviderCapabilities` is formed from a `SessionAudit` (which stores only toolUse, structuredOutput, systemPrompt, maxOutputTokens) | T005 names the fields, the kind from each record's providerKind and streaming from the kind default (fixed) |
| A1 | Ambiguity | LOW | spec SC-003 | "every MG-106-era fixture manifest": no such fixtures exist in tests/ | SC-003 measures against a stored literal of today's output (fixed; T008 already does this) |
| C1 | Coverage | LOW | FR-009 | "never reads credentials" had no task evidence | T008 adds a source scan of model_support.cpp for key ring, keyfile and credential headers (fixed) |
| D1 | Dependency | LOW | Assumptions | MG-1155 (capability fingerprint) is pending in the ledger | Divergence note kept in the spec; the fingerprint is read, not changed; not a predecessor |

Coverage: 11 FR, 5 SC, 14 tasks; every FR and SC has at least one task (100%). Constitution: clean (Qt-free core,
offline, mocks never count as real models, no credential read, old route kept, no migration). Critical: 0. After the
fixes: 0 open findings.
