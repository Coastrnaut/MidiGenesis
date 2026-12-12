# Contract: concurrent role realisation experiment (MG-1276)

`Result<RealisationReport> runConcurrentRealisation(std::string_view mglPlan, ai::ModelProvider& provider,
const RealisationOptions& options = {})`

- Refuses before any send: non-mock provider (`orch.realise.not_offline`), plan that does not parse/compile
  (`orch.realise.plan`), no pitched track (`orch.realise.no_tracks`).
- dryPlan: both arms listed with plannedCalls (tracks count / 1) and calls 0; provider never called.
- Run: concurrent arm = one job per track in one MG-373 batch; single arm = one whole-song job; both scored and merge
  checked (MG-745) against the base.
- `realisationReportJson(report)` stable JSON; `report.digest()` SHA-256 of its dump.
