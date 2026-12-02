# Data model: MG-557

No new report fields (MG-552 report, MG-553 acceptance records).

- Acceptance `no_main_overwrite`: main unchanged at every check before the promotion; after it +1 version, parent =
  previous head, content = draft.
- Acceptance `no_unapproved_provider_calls`: request intents 0 before the run, = limit (4) after it, unchanged after
  the cancellation; refusals: one at the limit, one after the cancellation; no provider, no network object.
- Gap step `session_promote_control` (owner MG-369).
- MOCK steps: method `mock`, zero interactions, detail starts with "MOCK agent (scripted, no provider)".
