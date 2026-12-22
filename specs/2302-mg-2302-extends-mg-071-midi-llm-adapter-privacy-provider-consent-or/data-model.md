# Data model: MG-2302

PhraseOutcome (existing: usedModel, engine, log), new:
| Field | Values | Rule |
|-------|--------|------|
| source | "mock" \| "model" \| "fallback" | mock: notes applied from a provider whose isMock() is true; model: from a provider that is not mock; fallback: deterministic strategy |
| modelValidation | bool | true iff source == "model" |
| validationNote | text | "mock result: not model validation" (mock), "fallback: not model validation" (fallback), "" (model) |
