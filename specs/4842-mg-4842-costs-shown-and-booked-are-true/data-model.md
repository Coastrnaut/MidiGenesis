# Data model: MG-4842

| Item | Change |
|---|---|
| `ProviderFailure::answerStarted` | new, false by default: the provider had accepted the request and begun its answer |
| `Preview::currency` | new last field, "USD" by default: the currency of the chosen model's price |
| Audit export, one line per request | new optional key `priced_as` (see the contract) |

Nothing new is stored in the song, the settings or the AI verbs' record. Costs that are already booked are not changed.
