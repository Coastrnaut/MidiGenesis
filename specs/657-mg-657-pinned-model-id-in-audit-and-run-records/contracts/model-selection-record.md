# Contract: model selection record and audit fields (MG-657)

## Run-record fragment

```json
{"selection":"pinned","model":"<id>","pinned_model":"<id>","reason":"pinned model chosen in the settings (the newest-Opus selection is not used)","announcement":"","capability_probe":"not_probed"}
{"selection":"newest","model":"<id>","pinned_model":"","reason":"newest Opus model available to this key (...)","announcement":"model not pinned; using <id>","capability_probe":"not_probed"}
```

Exactly six keys. Embedded by run-record writers (studio CLI R6-061/R6-064, experiment runners) under `model_selection`.

## Session audit

- Top level: `model_selection` (the fragment above; `selection: none` when unset).
- Each record: `selection`, `pinned_model`, `pin_held`, `capability_probe` in addition to the existing fields (`kAuditRecordFields`).

## Refusal

Pinned run, request model ≠ pinned id: response `ok=false`, failure code `connect.pinned_unavailable`, kind
`policy_refused`, not retryable; the inner provider is not called; record `pin_held: false`, `model` = the sent id,
`requested_model` = pinned id.

## Announcement

`model not pinned; using <id>` — exact text, in `ConnectResult.announcement` and first in `ConnectResult.notices`.
