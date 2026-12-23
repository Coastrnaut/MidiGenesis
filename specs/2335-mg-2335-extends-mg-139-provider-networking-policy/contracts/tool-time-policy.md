# Contract: tool-time network policy (MG-2335)

## C++ interface (mg_qtsupport, include/midigenesis/qt/netpolicy.h)

```cpp
using NetworkSettingsSource = std::function<std::optional<NetworkSettings>()>;
// Opens the per-user settings (or the given INI file) on every call; nullopt when they cannot be read.
NetworkSettingsSource perUserNetworkSettingsSource(QString settingsFile = {});
// Pure apart from calling `live` once: set-up decision, then the live decision; see data-model.md "Decision rule".
PolicyDecision evaluateAtSendTime(const QString& url, const NetworkSettings& setup, const NetworkSettingsSource& live);
```

## Behaviour guarantees

| Case | Result | Sent |
|---|---|---|
| no live source | exactly `evaluateEndpoint(url, setup)` (MG-139/MG-170) | as before |
| set-up refuses | set-up code, `toolTime = false` | nothing |
| set-up allows, live allows | set-up decision | yes (then MG-170 resolved-address checks, MG-3774 guard) |
| set-up allows, live refuses | live code (`net.offline`, `net.local_only`, `net.not_allowlisted`, `net.port`, `net.scheme`, ...), reason ends "(network settings changed after the work started)", `toolTime = true` | nothing; no lookup, no network object |
| live source returns nullopt | judged as offline → `net.offline`, `toolTime = true` | nothing |
| 3xx answer | never followed; target judged with `evaluateAtSendTime(target, setup, live)`; failure `net.redirect` names target and code | no contact with the target |

## Tool loop

`mg::ai::runToolLoop` returns the first failed round's failure (`ToolLoopResult.failure`); a tool-time refusal or a
`net.redirect` therefore ends the loop with `providerCalls` equal to the rounds actually handed to the transport. No
round is resent and no other provider is tried.

## Diagnostic codes

No new codes. Existing MG-139/MG-170/MG-1358 codes are reused; `PolicyDecision.toolTime` marks a tool-time refusal.

## Test names

- `test_mg2335_tool_time_allowlist` (QtTest program, all cases) and its alias `backlog.r8_062.ac01`.
- No new CLI command, MCP tool or schema literal: the interface index is unchanged.
