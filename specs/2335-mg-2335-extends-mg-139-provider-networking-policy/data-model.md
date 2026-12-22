# Data model: MG-2335

No stored data is added. In-memory types (mg_qtsupport):

## NetworkSettingsSource
- `std::function<std::optional<NetworkSettings>()>`; empty function = no live check (old route).
- Returns the person's current settings; `std::nullopt` = unreadable → judged as `NetworkSettings{}` (offline, empty).
- Reads only `network/mode`, `network/allowlist`, `network/localProfiles`.

## PolicyDecision (extended)
- existing: `allowed`, `code`, `reason`, `url`.
- new: `toolTime` (bool, default false): true only when the set-up settings allowed and the live settings refused.

## Fields that carry the source
| Type | Field | Default | Copied to |
|---|---|---|---|
| `GuardedHttpRequest` | `liveNetwork` | empty | read by `guardedPostJson`, `judgeRedirect` |
| `LlmEndpointConfig` | `liveNetwork` | empty | `hr.liveNetwork` in `sendOnce` and model listing |
| `ClaudeConfig` | `liveNetwork` | empty | `hr.liveNetwork` in `ClaudeMessagesProvider::send` and `ClaudeBatchRoute::call` |
| `ProviderChainOptions` | `liveNetwork` | empty | the chosen `claude`/`local` config when it has none |

## Decision rule (evaluateAtSendTime)
1. `s = evaluateEndpoint(url, setup)`; refused → return `s`.
2. No source → return `s`.
3. `live = source()`; nullopt → `NetworkSettings{}`.
4. `l = evaluateEndpoint(url, live)`; allowed → return `s`; refused → return `l` with reason suffix and `toolTime = true`.
