# Data model: MG-586 Start screen

## StartScreenContext (input to the show rule)

`songOpen` (bool), `dontShowAgain` (bool), `smoke` (bool). Show iff `!songOpen && !dontShowAgain && !smoke`.

## Per-user preferences

| Key | Values | Default / damaged |
|---|---|---|
| `ui/startScreen/dontShowAgain` | `true` / `false` | `false` (anything but exact `true`) |
| `ui/startScreen/recent` | one location per line, newest first, at most 8 | empty; blank lines, lines over 1024 characters or containing control characters dropped; duplicates (case-insensitive) dropped |
| `ai/onlineOffer/choice` (MG-585) | `undecided` / `ai` / `offline` | `undecided` |

## RecentSongs entry

`location` (folder or `.mgproj` path, as given), `name` (last path component, `\` or `/`), `exists` (checked by the Qt
layer at display time, not stored). Adding moves an existing location (case-insensitive) to the front; the list is
capped at 8.

## StartItem

| id | label | recommended | mnemonic |
|---|---|---|---|
| `compose_ai` | Compose with AI (recommended) | yes | A |
| `compose_offline` | Compose offline | no | O |
| `open_recent` | Open recent | no | R |

## ConnectionOutcome (seam)

`kind`: Connected | Cancelled | Failed; `target` (mg::ai::ProviderTarget, Connected), `reason` (mg::ai::FallbackReason,
Failed), `consentRecorded` (bool), `isMock` (bool; mocks are labelled in the state text).

## Connection state words

| OfferMode | Text |
|---|---|
| Offered | "Not connected. Nothing is contacted until you choose Compose with AI." |
| Accepted | "Connecting to <provider>..." |
| Connected | "Connected to <provider>." (+ " (mock)" for a mock) |
| Offline | "Composing offline. No AI provider is contacted." |
| Fallback | "Offline: " + last announcement message |

## ActionJourney

Ordered list of action labels; `reachedComposing()` marks the index; `actionsToComposing()` returns the count or -1.
