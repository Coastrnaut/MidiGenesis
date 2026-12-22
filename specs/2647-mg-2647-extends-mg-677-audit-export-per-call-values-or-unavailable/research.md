# Research: MG-2647 part 1

## R1 Build per call
- Decision: `app_version` from `SessionAudit::appVersion` (the build that wrote the audit), the same on every call of one
  audit; "unknown" when empty.
- Rationale: the record holds no per-call build; one audit is one build.
- Alternatives: the exporting build (rejected: says nothing about the recorded calls).

## R2 Fingerprint
- Decision: copy only `none`, `unknown` or `mg.capfp/1:` followed by lowercase hex; else "unknown". Not passed through
  the 64-character cut (the value is 75 characters).
- Alternatives: redactTelemetryValue (rejected: would cut the hash).

## R3 Unknown rules (per exported field)
- model: model_reported false. millis: null. usd: null. tokens: usage not reported. stop_reason_raw: empty.
  effort_sent: null. runtime/weight_format/quantisation: "unknown". capability_fingerprint: "unknown".
  app_version: "unknown". Fixed order as in FR-004.
