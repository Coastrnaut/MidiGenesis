# Research: MG-1370

## R1 Flag or failure
- Decision: add `bool refused = false` to `ProviderResponse`, and also set `ok = false` with error "the model declined
  the request" when the reply was answered with a refusal stop.
- Rationale: with `ok = false`, MG-2570's no-resend branch covers it even if an older caller ignores the new flag; the
  flag gives the distinct code `plan.refused`.
- Alternatives: carrying the whole StopReason in ProviderResponse: larger change to an MG-061 struct used by mocks.

## R2 Where the offline fallback is skipped
- Decision: in `planWithFallback` and `planWithStructuredFallback`, a refused plan returns the failure and sets
  `rep.note = "refused by the model; nothing more was sent"`, like the cancel case at structured.cpp:491-494.
- Rationale: the clarification (owner ruling pending): an offline song after a refusal would quietly do what the model
  declined.
- Alternatives: keep the announced fallback: allowed by the offline rule, but listed as the other option for the ruling.

## R3 Message text
- Decision: `plan.refused`: "The model declined this brief; nothing more was sent. Reword the brief, or choose Offline
  to generate without the model."

## R4 Alias names
- Decision: `backlog.cap_0084.ac01_llm_song_plan`, `backlog.cap_0084.ac01_role_fallback` and
  `backlog.cap_0084.ac01_factory_run` run the existing executables with the same arguments. The Qt case
  `test_structured` gets `backlog.cap_0084.ac01_structured` inside the Qt guard.
