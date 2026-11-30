# Data model: MG-484

- **RouteTarget** `{offline: bool, profileId: string}`. When not offline, profileId is `pp_` + 16 lowercase hex.
- **RoutingTable**: `default` RouteTarget (offline initially); `roles` map from roleId (one of the 20 built-in ids) to a RouteTarget; `tasks` map from taskId (`[A-Za-z0-9._:-]{1,128}`, at most 1024 entries) to a RouteTarget.
- JSON: `{"version":1,"default":{"offline":true},"roles":{"harmony_specialist":{"profile":"pp_..."}},"tasks":{"chorus.melody":{"offline":true}}}`.
- **Selection** `{target, source ∈ default|role|task}`.
- **DispatchRecord** `{role, task, source, offline, profileId, kind, requestedModel, responseModel, providerName, mock, sent, ok, failureCode, message}`. It contains no prompt text and no secrets.
