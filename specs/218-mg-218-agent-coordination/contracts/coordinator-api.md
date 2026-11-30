# Contract: coordinator API (MG-218)

Header `include/midigenesis/orchestration/coordinator.h`, namespace `mg::orch`, part of mg_core (no Qt).

- `std::vector<std::string> coordinatorRoles()` — runnable role ids in stage order.
- `std::vector<std::string> defaultSessionRoles()` — default order (without lead_composer).
- `std::optional<std::string> validateSessionConfig(const SessionConfig&)` — `orch.coord.bad_config` reason.
- `Footprint footprintOf(const Snapshot& base, const ChangeRequest& r, std::string* failure)` — dry run; `failure`
  set when the request is invalid (MGL error or lock violation).
- `std::vector<std::string> overlapCells(const Footprint&, const Footprint&)` — empty when disjoint; `"*"` for whole.
- `std::vector<SessionProposal> mergeProposals(const Snapshot&, std::vector<SessionProposal>)` — stable sort by
  (stage index, order); decisions `invalid`, `conflict` (reason names the earlier id and cells), `kept`.
- `class Coordinator(CompositionState&, SessionConfig)`:
  - `SessionStatus run()` — plan stage (stage lead plan, return `awaiting_approval`) or the remaining stages; stages
    kept proposals with the role as author; never approves;
  - `std::size_t refresh()` — re-stages or withdraws stale session proposals; returns the number re-staged;
  - `void cancel()` — thread-safe; honoured before every role step;
  - `findings()`, `proposals()`, `log()`, `usage()`, `status()`, `error()`;
  - `Json toJson()` — deterministic report (no prompts, no secrets).
- Error codes: `orch.coord.bad_config`, `orch.coord.cancelled`, `orch.coord.state` (state refused staging).
