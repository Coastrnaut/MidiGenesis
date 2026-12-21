# Data model: MG-3798

| Output | Served | Pinned | Change |
|---|---|---|---|
| Session audit record | `model` | `pinned_model` | `model_reported: false` when an accepted answer named no model |
| Table of calls: call line and configuration | `model` | `pinned_model` | `pinned_model` added; `model_reported: false` as above |
| Factory cell record | `model_served` | `model_pinned` | `model_pinned` added |
| Factory run record, result | `served_model` | `requested_model` | none |
| Direct call record, closing line | `model_served` | `model_pinned` | both added |
| Draft provenance | `servedModel` | `model` | added, only when it differs; at most 128 bytes |
| Comparison column | `servedModel` | `model` | added, only when it differs |

An empty pinned name means that no model was pinned. An empty served name means that none was reported or nothing answered.

**Finding of the check**: output name, place of the entry (for example `records[2]`), and which of the two is missing.
