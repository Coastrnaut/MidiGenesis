# Data model: context section routes (MG-3852)

## Context choice (every route)
| Field | Type | Rule |
|---|---|---|
| context arm | boolean | default off |
| context section | integer, 1-based, optional | needs the context arm (`regen.context_required`); outside the list, zero bars or overlapping the bars: `regen.context_section` |

## Report (when a section is chosen)
| Field | Meaning |
|---|---|
| `context_section` | the chosen section (1-based) |
| `context_window` | `{begin, end}` ticks read on its side |

## Request additions
- `arrange::AlternativesRequest`: `contextAware` (false), `contextSection` (unset).
- `orch::NativeVariantOptions`: `contextSection` (unset); `contextAware` exists.
No stored record changes.
