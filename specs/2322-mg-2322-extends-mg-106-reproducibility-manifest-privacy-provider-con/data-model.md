# Data model: MG-2322

All in mg_core (Qt-free), built in memory; nothing new is stored in the workspace.

## SupportObservation
- `mock` (bool), `completed` (bool), `toolsOffered` (bool), `endedWithToolCall` (bool), `structureRequested` (bool),
  `modelReported` (bool), `servedModel`, `requestedModel` (ids only).

## ModelSupportFact
- `name`: tool_use | structured_output | system_prompt | streaming | max_output_tokens | context_tokens | reasoning |
  effort_levels | served_model
- `value`: Json (bool, integer, array of strings, string, or null when unknown)
- `basis`: declared | assumed | observed | conflict | unknown
- `source`: "model metadata" | "provider kind default" | "recorded calls" | "" (unknown)
- `observedCalls`: count (observed and conflict only)
- `expected`: {value, basis} (observed and conflict entries; basis declared | assumed | unknown, or `requested` for
  served_model only)
- Rule: observable facts are only tool_use, structured_output, served_model.

## ModelSupportRecord
- `schema` = `mg.model_support/1`, `provider`, `providerKind`, `model` (requested), `servedModels` (observed ids),
  `realCalls` (completed, non-mock), `mockCalls`, `hints` ("recorded" | "not recorded"), `facts` (fixed order above).
- One record per provider and model; arrays sorted by provider, then model.
- Never holds: prompt, answer, header, host, path, request id, credential, e-mail.

## Where it appears
- Session audit JSON: `model_support` (array of records) beside `capability_fingerprints`; absent in older audits.
- Manifest (generation_settings.json): `modelRequest.support` (one record) only when the plan's audit row is readable.
