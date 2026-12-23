# Contract: local-network consent and checked address (MG-2334)

## Consent request for `http://192.168.1.20:1234/v1` (local provider, approved profile)

| Field | Value |
|---|---|
| providerName | `openai-compatible@192.168.1.20:1234` (unchanged rule) |
| destination | `http://192.168.1.20:1234` |
| otherComputer / unencrypted | true / true |
| textVersion | 3 |
| dataCategories | `localServerDataCategories()` |
| localServerLogNote | "The server on that computer may keep its own prompt log; MidiGenesis cannot check its settings." |

`describeConsentRequest` adds, after the Destination line:
- `Where: another computer on your local network (192.168.1.20:1234)`
- `Sent unencrypted over your local network: other devices on it could read it.` (HTTP only)

Loopback and Claude requests: byte-identical to today (MG-1196 texts).

## Transport

```cpp
struct GuardedHttpRequest { /* ... */ QString checkedOrigin; };   // empty = no check
struct LlmEndpointConfig  { /* ... */ QString checkedOrigin; };   // copied into every request it sends
bool sameOrigin(const QString& a, const QString& b);               // netpolicy.h, pure
```

Order in `guardedPostJson`: UI-thread refusal → policy decision (MG-139/170, MG-2335 when landed) → checked address →
live-call guard (MG-3774) → resolved-address checks (MG-170) → network object.

Refusal: code `net.unchecked_destination`, reason `the request would go to <host:port>, but consent was given for
<host:port>; nothing was sent`; `requestLeft()` is false.

## Factory

`ProviderFactory::build` with `consentStore` + `consentRequest` and a `local` config: if
`!sameOrigin(consentRequest->destination, local->baseUrl)` → `factory.consent_destination_mismatch` ("the consent was
asked for another address than the provider would use; nothing was built"); else `local->checkedOrigin =
consentRequest->destination` when empty.

## Tests

- `test_mg2334_local_network_consent` (QtTest program), aliases `backlog.r8_061.ac01` (slots for texts, versions and
  consent refusals) and `backlog.r8_061.ac02` (slots for address checks and the factory). No new CLI command, MCP tool
  or schema literal.
