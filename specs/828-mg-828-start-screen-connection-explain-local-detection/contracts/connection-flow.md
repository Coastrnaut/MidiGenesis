# Contract: studio connection flow (MG-828)

## Core
- `Status OnlineOfferPolicy::withdraw(const OfferSnapshot&)`: codes `offer.not_accepted`, `offer.invalid_snapshot`; never announces.

## Connect Claude dialog (object names, accessible names)
- status label `connectClaudeStatus` (existing): contains the detection sentence after a non-Found result.
- `connectClaudeOpenAiSettings` "Open AI settings": hidden until a detection sentence is shown.
- `connectClaudeComposeOffline` "Compose offline": hidden until a detection sentence is shown.

## Flow outcomes
| Person action | Policy | Claude-accepted flag | Outcome |
|---|---|---|---|
| Cancel (dialog or local offer) | withdraw(snapshot) | restored | Cancelled |
| Open AI settings | withdraw(snapshot) | restored | Cancelled, AI settings opened |
| Compose offline | withdraw(snapshot) | restored | Cancelled + offlineChosen (caller: chooseOffline, one announcement) |
| Connect fails | unchanged (caller falls back, announced) | stays | Failed |

## Start screen state text after Cancel from offered
"Not connected. Nothing is contacted until you choose Compose with AI."
