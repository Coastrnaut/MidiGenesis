# Quickstart: MG-3655

Build (slot, through the build token): targets `mg_core_tests` and `test_api_verb_route`.

Run:
- `ctest --preset agent-ninja-release -R "^core.api_verb_route"` -> `api_verb_route_check: OK` (send, consent, journal,
  record, key ring, stop, crash scan, pooling, zero calls on every refusal).
- `ctest --preset agent-ninja-release -R "^test_api_verb_route$"` (offscreen) -> Create through the API route with the
  scripted mock; a chosen-but-missing Claude Code never uses the API.

Expected: one mock call per confirmed Create; no outbound connection; records under the test's temporary folder only.
See [contracts/api-route-contract.md](contracts/api-route-contract.md) and [data-model.md](data-model.md).
