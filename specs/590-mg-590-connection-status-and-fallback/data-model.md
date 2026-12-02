# Data model: MG-590 Connection status and fallback

## ConnectionStatus (mg::ai, in memory)
| Field | Rule |
|---|---|
| state | offline, connecting, connected, paused, error |
| cause | none, not_connected, user_offline, consent_missing, invalid_key, rate_limited, budget_stop, outage, network, other |
| provider, providerLabel, model | the person's chosen provider (never changed by a failure) |
| failureCode, httpStatus, retryAfterMs | last failure (code only; no message) |
| offlineFallback | true after a connection failure until a check or request succeeds |
| retryAvailable | true in paused / error / consent-missing fallback; false while connecting |
| sequence | +1 per change |

## Transitions
| From | Event | To | Announcement | Action |
|---|---|---|---|---|
| any | connectRequested(provider≠offline) | connecting | polite | none |
| any | connectRequested(offline) / wentOffline | offline (user_offline) | polite if changed | none |
| connecting/connected/paused/error | connected(model) | connected | polite if not already connected | none |
| any with provider | failed(connection failure) | paused / error / offline(consent) + fallback + Retry | assertive | none |
| any | failed(request-level) | unchanged | none | none |
| any with provider | budgetStopped | paused (budget_stop) + fallback + Retry | assertive | none |
| paused/error/offline-fallback with Retry | retryRequested | connecting (fallback kept, no Retry) | polite | CheckConnection |
| provider offline | failed / connected / retry / budget | unchanged | none | none |

Invariants: `resendsRequest == false`, `switchesProvider == false` on every transition; identical repeats are no change.
