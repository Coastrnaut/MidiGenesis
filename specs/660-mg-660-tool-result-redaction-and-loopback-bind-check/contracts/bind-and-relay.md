# Contract: bind check, relay audit and consent (MG-660)

Qt-free functions in `mg::ai` (headers `midigenesis/ai/connection_status.h`, `midigenesis/ai/consent_policy.h`).

| Function | Input | Output | Side effects |
|---|---|---|---|
| `classifyAddress(addr)` | address string | AddressClass | none |
| `localBindWarnings(obs)` | BindObservation | vector<ConnectionWarning> (empty = loopback only) | none |
| `auditHosts(hosts)` | hosts or origins | vector<ConnectionWarning> with `ai.host.relay_endpoint` | none |
| `relayHostSuffixes()` | - | fixed list (research R5) | none |
| `consentRequired(kind, remote, policy, obs, action)` | as existing + observation | bool | none |

Consent with observation: Claude true; Offline/Mock false; LocalCompatible `remote || policy.loopback == Require ||
!localBindWarnings(obs).empty()`. Never contacts, resolves or reads anything. No new exit codes or CLI commands.

## Redaction contract additions (privacy)
- JSON credential field values -> `"[secret]"` (field list in plan.md Design 1); bare `token` excluded.
- `sk-` (>= 20 chars), `gh[pousr]_`, `AKIA`, `xox?-` keys -> `[secret]`.
- Tool-call inputs of earlier assistant turns: string values redacted; values under credential keys -> `"[secret]"`.
- Counted in `RedactionReport::secrets`.
