# Contract: connect_reopen.h (mg_core, Qt-free)

- `ReopenCheck checkSavedModelOnReopen(const SavedConnection&, std::int64_t nowEpoch)`: never sends; `requestsSent` 0.
  - retired = marked `retired` in the kept list, or `retiresEpoch` there lies on a UTC day before `nowEpoch` (0 = not stated). For
    the second case the announcements below say "was due to retire on <date>, so it won't be used." instead of "is retired. Nothing was sent.".
    Neither is ever offered.
  - no kept list, empty model, or model not in the kept list → `old_route`, no announcement.
  - model listed and not retired → `current`.
  - model retired, an Opus offered → `retired_offer`, announcement
    "The saved Claude model <id> is retired. Nothing was sent. Use <offer> instead?".
  - model retired, no Opus → `retired_no_offer`, announcement
    "The saved Claude model <id> is retired. Nothing was sent. Connect again to choose a model.".
- `SavedConnection applyReopenAnswer(SavedConnection, const ReopenCheck&, bool accept)`: accept with an offer sets the model.
- `NextStepModel nextStepModel(const SavedConnection&, std::int64_t nowEpoch)`: held with `connect.saved_model_retired` when
  the model is retired in that sense, with the message "The saved Claude model <id> is retired. Nothing was sent. Connect again to choose a
  model." or "The saved Claude model <id> was due to retire on <date>, so it isn't used. Nothing was sent. Connect again to choose a model.";
  otherwise allowed with the saved model (old route included).
- `ConnectFlow connectFlowSteps(ConnectEntry, const std::optional<DetectedLocal>&)`: same steps for both entries; consent
  first; `local_offer` only when `isLoopbackHost(host)`.
- `Json reopenCheckToJson(const ReopenCheck&)`, `Json connectFlowToJson(const ConnectFlow&)`: keys `state`, `announcement`,
  `requests_sent`, `offered_model`; `entry`, `steps`, `local_offer`.
- No key, account or credential text appears in any output.
