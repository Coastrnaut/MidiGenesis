# Data model: MG-585 Online-offer default policy

## OfferChoice (persisted per user)

| Value | Text | Meaning |
|---|---|---|
| Undecided | `undecided` | Not answered (also: missing, unknown, damaged). AI is offered and preselected. |
| Ai | `ai` | The person accepted AI earlier. AI is preselected; contact still refused until a connection is started this session. |
| Offline | `offline` | The person chose offline. The studio composes offline; AI can be enabled later. |

Settings key: `ai/onlineOffer/choice`. Parsing is exact (lower case); anything else is `undecided`.

## OfferMode (session only, never persisted)

| Mode | Id | Contact | Entered by |
|---|---|---|---|
| Offered | `offered` | refused (`offer.not_accepted`) | construction with `undecided` or `ai` |
| Accepted | `accepted` | allowed for the chosen provider when consent is satisfied | `accept(provider)` |
| Connected | `connected` | same as Accepted | `connected()` after Accepted |
| Offline | `offline` | refused (`offer.offline`) | `chooseOffline()` or construction with `offline` |
| Fallback | `fallback` | refused (`offer.offline`) | `fallback(reason)` from Offered (AI asked for from the offer but unusable, e.g. `not_configured`), Accepted or Connected; refused automatic switch while a provider is in use |

Transitions: Offered -> Accepted -> Connected; Offered/Accepted/Connected -> Offline (person); Offered/Accepted/Connected ->
Fallback (failure); Offline/Fallback -> Accepted (person accepts again). `accept()` from any mode replaces the target.

## ProviderTarget

`name` (display, e.g. `claude@api.anthropic.com`, no key), `kind` (mg::ai::ProviderKind), `remote` (bool).
Accepting `Offline` kind is refused (`offer.not_a_provider`); `Mock` is accepted (tests) and stays labelled mock by the
provider layer.

## ContactDecision

`allowed` (bool), `code`: `""` | `offer.not_accepted` | `offer.offline` | `offer.provider_mismatch` |
`offer.consent_missing`.

## FallbackAnnouncement

`reason` (enum), `reasonId` (`declined`, `stored_offline`, `connection_failed`, `provider_refused`, `consent_revoked`,
`switch_refused`, `not_configured`), `message` (one or two sentences, plain language), `retryHint`, `provider` (display
name or empty). Never contains a key, an e-mail address or prompt text; `detail` passed by callers is reduced to a
fixed reason sentence (callers' free text is not copied).

## Invariants

1. mode in {Offline, Fallback} implies `announcements()` is non-empty and its last entry was produced by the transition
   into that mode.
2. A repeated identical `fallback(reason)` while already in Fallback with the same reason adds no announcement.
3. `mayContact()` is allowed only in Accepted/Connected, for the accepted target, with consent satisfied.
4. `requestSwitch(..., Automatic, ...)` never changes the target; it moves to Fallback (`switch_refused`).
5. `mayAutoResend(Uncertain) == false`.
