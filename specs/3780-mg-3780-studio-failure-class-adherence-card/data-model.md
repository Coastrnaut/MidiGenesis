# Data model: MG-3780

**GenerationFailure**: `id` (provider | too_long | brief | generation), `label`, `advice` (retry | shorten | fix),
`adviceText`. Closed list of four (`generationFailureClasses()`).

**AdherenceCard**: `ok` (the check ran), `note` (one line when it could not run, e.g. the description states nothing
to check), `checked` (count of items), `unmet` (list of items `{section prompt|structure, constraint, requested,
actual, hard}` with `satisfied == false`, in JSON order).
