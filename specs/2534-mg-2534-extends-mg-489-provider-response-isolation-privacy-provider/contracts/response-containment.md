# Contract: response containment (MG-2534)

Qt-free, I/O-free functions in mg_core (names are the planned product surface; no CLI or MCP name is added).

## Codes
| Code | Where | Meaning |
|------|-------|---------|
| `ingest.role_action` | role result ingestion | a role whose built-in profile does not propose returned a non-empty note patch |
| `orch.songtool.not_permitted` | `song.propose_change` tool | the calling role may not propose; nothing staged |
| `orch.correction.not_permitted` | correction offer | "ask again" chosen by an agent or the system |
| `orch.correction.decided` | correction offer | a choice on an offer already decided |
| `orch.correction.accepted` | correction offer | the result is not quarantined; no offer |
| `ws.service.stale` | correction offer | "ask again" after the head moved from the offer's base |
| existing: `response.unexpected_tool`, `tool.unknown`, `ingest.tool_call`, `net.redirect`, `ingest.provider`, `structured.truncated` | unchanged |

## Functions
- `providerRouteTable()` -> rows (data-model.md); `missingRoutes()` -> route kinds without a row (empty when complete).
- `roleMayPropose(role)` -> bool; unknown role -> true.
- `songFingerprint(service)` -> canonical bytes.
- `correctionOfferFor(result, baseToken)` -> offer; error `orch.correction.accepted` when the result is not quarantined.
- `askAgainRequest(offer, actor, headToken)` -> request text (fixed issue lines appended, no model text) or one of the
  errors above. Sends nothing.

## Guarantees
- A quarantined result or tool run leaves `songFingerprint` byte-identical.
- An isolation denial is sent once and never repaired; schema/meaning failures are repaired at most `maxAttempts - 1` times.
- Every HTTP route refuses a 3xx with `net.redirect` and makes no second request.
