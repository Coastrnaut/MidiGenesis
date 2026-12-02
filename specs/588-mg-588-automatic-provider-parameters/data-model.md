# Data model: MG-588

## ModelMetadata (core)

kind (Claude or LocalCompatible), modelId, contextTokens (0 = unknown), maxOutputTokens (0 = unknown),
structuredOutput and toolUse (optional bool), effortKnown, effortSupported, effortLevels (subset of low, medium, high,
xhigh, max).

## DerivedValue<T>

value, source (`models_api`, `local_server`, `capability_table`, `default`, `override`), note.

## DerivedParameters

| Key | Type | Claude default | Local default | Override range |
|---|---|---|---|---|
| context_tokens | int64 | metadata, else table, else 200,000 | server value, else 0 (unknown) | 0..16,000,000 |
| model_max_output_tokens | int64 | metadata, else table, else 32,000 | context/2, else 4,096 | not editable |
| request_output_tokens | int | min(8,192, max, context/4) | min(4,096, max, context/4) | 1..64,000, at most the model maximum, below the context |
| effort | string | "medium" if offered, else "" | "" | "" or an offered level |
| structured_output | bool | metadata, else on | server flag, else on | on/off |
| tool_use | bool | on (table) | server flag, else on | on/off |
| timeout_seconds | int | 120 | 300 | 1..600 (Claude), 1..900 (local) |
| max_requests_per_session | int | 50 | 0 (no limit) | 0..10,000 |
| session_token_budget | int64 | 2,000,000 | 0 (no limit) | 0..1,000,000,000 |

## ParameterOverrides (persisted, JSON version 1)

The optional keys above, except model_max_output_tokens. Unknown keys are ignored. Wrong types load as no overrides.

## Settings layout

`providers/parameters/<claude|local>/overrides`, `.../derived`, `.../metadata` (JSON text) and `providers/claude/effort`.
