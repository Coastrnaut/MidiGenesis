# Research: MG-2216

## R1 Versioning
- Decision: new id `mg.role.result/2`; `/1` unchanged.
- Rationale: `roleResultSchema().dump()` is embedded in recorded prompts (tests/tools/real_validation.cpp) and sent as the GUI output schema; adding even an optional property changes those bytes. A closed /1 schema must keep refusing unknown fields.
- Alternatives: optional `claims` in /1 (rejected: changes recorded prompt bytes); free-text claims in the summary (rejected: not structured, the RS-015 gap).

## R2 Validation
- Decision: reuse the findings rules: count cap 64 (`ingest.oversized`), text/evidence 1..500 bytes, track <= 64 bytes, bar and track in scope (`ingest.claim`), cleaning with the findings' `cleanText`.
- Rationale: one rule set for role-authored text; no new limits to document.
- Provider compatibility: `ai::checkProviderSchema` must accept the /2 schema (optional fields in closed objects already occur in /1's `modify`).

## R3 Residual check
- `git grep -n claim src/orchestration/result_ingestion.cpp` before this feature: 0 hits (ledger AC-1 gap verified).
- T001 result: at f8c0427bbb~1, `grep -ci claim src/orchestration/result_ingestion.cpp` = 0; sha256 of `roleResultSchema().dump()` built from that source = a3d1fa803210ca37d05920bb7ee809d4f14690ad977c5b931d1fde42bc466571 (measured with a temporary probe build, not committed), pinned in tests/core_standalone/mg2216_claims_check.cpp.
