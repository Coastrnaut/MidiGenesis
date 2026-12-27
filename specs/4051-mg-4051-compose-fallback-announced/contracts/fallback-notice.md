# Contract: Compose plan fallback notice (MG-4051)

| Plan outcome | planProvenance | Notice | Status bar |
|---|---|---|---|
| provider plan used | the provider's | none | "Compose done (plan: <provenance>)" |
| provider failure or rejected plan | algorithmic | one, with the note (code, kind or message, requests, "nothing was sent again") | "... (plan: algorithmic) - made offline: the AI plan failed (see notices)" |
| no provider configured | algorithmic | none | as today |
| cancelled | - | none (the job is cancelled) | as today |
