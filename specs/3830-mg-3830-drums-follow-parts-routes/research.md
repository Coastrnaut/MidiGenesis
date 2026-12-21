# Research: MG-3830

## Which note comparison is right for the tool?

- **Decision**: compare track, start and pitch of every note with the engine's song for the same request, with zero revision rounds.
- **Rationale**: `windowPatch` in the full-song workflow cuts a note at its section's end and joins two notes on the same start and pitch. Both happen for every song, with or without the rule, so durations are not a measure of the rule.
- **Alternatives considered**: comparing with the workflow run directly on the request (it would pass even if the workflow lost notes); comparing whole notes (fails for reasons unrelated to this feature).

## What does the command compose?

- **Decision**: the tests compare with `composeSong` on the stored request.
- **Rationale**: `generate` builds a request and calls the same function; `cli.beat_feel` (MG-2073) already proves that the command's flag sets the field.

## How does the switch reach songs planned by a model?

- **Decision**: a last parameter `drumsFollowParts = false` on the two compose functions; it is set on the request after the plan has come back.
- **Rationale**: these ways build the request inside the job and never call the dialog's `request()`, so a switch read only there would be ignored without a word. Existing callers keep their behaviour.
- **Alternatives considered**: a new plan field (would change the text sent to the model and every registered prompt hash).
