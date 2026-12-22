# Data model: MG-2334

## ConsentRequest (extended, include/midigenesis/qt/consent.h)
| Field | Type | Default | In consent key? | Rule |
|---|---|---|---|---|
| existing fields | | | provider, destination, model | unchanged |
| `otherComputer` | bool | false | no | true for a compatible server whose host is a private-network literal (`isPrivateLanHost`) |
| `unencrypted` | bool | false | no | true when `otherComputer` and the scheme is `http` |
| `textVersion` | int | 1 | no | 3 (`kLanConsentTextVersion`) when `otherComputer` |
| `dataCategories` | list | default | no | `localServerDataCategories()` when `otherComputer` |
| `localServerLogNote` | text | "" | no | `lanServerLogNoteText()` when `otherComputer` (never the probe of this computer) |

## Checked address
- `GuardedHttpRequest.checkedOrigin` and `LlmEndpointConfig.checkedOrigin`: QString, empty = no check (old route).
- Value: `scheme://host:port` as produced by `origin()` (providersettings.cpp:66) or the consent request's destination.
- Equality: `sameOrigin(a, b)`: scheme case-insensitive, host lower case without trailing dot and brackets, effective
  port (80/443 default); path, query and user info ignored (user info is refused earlier by the policy).

## Consent store
- No schema change; a grant for an `otherComputer` request is written with `text_version` 3.

## Codes
- `net.unchecked_destination` (new, transport): the admitted destination differs from the checked address.
- `factory.consent_destination_mismatch` (new, factory): the consent gate's request names another address.
- Existing: `consent.required`, `provider.live_refused`, `net.local_only`, `net.ok_local_profile`.
