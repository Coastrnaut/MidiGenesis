# Data model: MG-828 (R6-252)

## OfferSnapshot (core, never stored)
| Field | Type | Rule |
|---|---|---|
| mode | OfferMode | offered, accepted, connected, offline, fallback |
| choice | OfferChoice | undecided, ai, offline |
| target | optional ProviderTarget | required when mode is accepted or connected |

## withdraw transitions
| Current mode | Result |
|---|---|
| accepted | restore snapshot (mode, choice, target); announcements unchanged; ok |
| connected, fallback, offline, offered | refuse `offer.not_accepted`; no change |
| any, snapshot accepted/connected without target | refuse `offer.invalid_snapshot`; no change |

## Detection state -> Connect Claude step
| State | Status line | Extra buttons |
|---|---|---|
| found (with offer) | local-model offer dialog instead | - |
| every other state | `detectStateText(state)` | Open AI settings, Compose offline |
