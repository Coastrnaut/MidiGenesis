# Contract: critique iteration API (MG-219)

Header `include/midigenesis/orchestration/critique_iteration.h`, namespace `mg::orch`, mg_core (no Qt).

- `std::optional<std::string> validateIterationOptions(const IterationOptions&)`.
- `IterationResult iterateCritique(const Snapshot& snapshot, const IterationOptions& options = {}, const std::atomic<bool>* cancel = nullptr)` —
  never changes shared state; deterministic offline.
- `double findingLoad(const CriticReport&)` — sum of |deviation| over findings.
- `struct IterationProposal { std::optional<ChangeRequest> request; std::string error; }`;
  `IterationProposal iterationProposal(const Snapshot& snapshot, const IterationResult& result, int round)` — combined
  transaction of accepted rounds up to `round`, author `revision_specialist`, verified by dry run against the recorded
  revision; errors `orch.iter.bad_round`, `orch.iter.not_reproducible`.
- `Json iterationResultToJson(const IterationResult&)`.
- `std::string iterationStopName(IterationStop)`.
