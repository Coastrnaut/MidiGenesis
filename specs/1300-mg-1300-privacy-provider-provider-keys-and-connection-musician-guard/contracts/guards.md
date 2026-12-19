# Contract: provider key and connection guards (mg::ai, Qt-free)

- `KeyShapeIssue keyShapeIssue(std::string_view value)` and `std::string keyShapeIssueName(KeyShapeIssue)`.
- `validateKeyShape` refuses every issue with `connect.key_format`; messages never contain the value; wrong_provider:
  "This looks like a key for another AI provider ..."; url: "This is a web address, not a key ...".
- `ClaudeConnector::validate`: on a shape refusal `error.reason = keyShapeIssueName(...)`, `requests == 0`.
- `std::vector<RecoveryOffer> connectRecoveryOffers(const ConnectError&)`: StoreFailed -> {WorkOffline, LocalModel};
  otherwise empty. `recoveryOfferName`.
- `ProviderReadiness readinessFromListing(const ValidationOutcome&)`; `void recordPlanCheck(ProviderReadiness&, bool ok,
  std::string firstReason)`; `std::string connectionStatusLine(const ProviderReadiness&)`;
  `std::string planStatusLine(const ProviderReadiness&)`; `Status mayStartTestGeneration(const ProviderReadiness&)`
  with codes connect.not_listed, connect.plan_invalid, connect.generation_consent.
