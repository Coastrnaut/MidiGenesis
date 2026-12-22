# Data model: MG-2222

## PlanStatedValues (derived, not stored)

| Field | Meaning | Source |
|-------|---------|--------|
| tempo | the person stated a tempo | `!draft.defaults.tempo` |
| metre | the person stated a metre | `!draft.defaults.metre` |
| key | the person stated a key | `!draft.brief.key.empty()` or a key found in `draft.brief.prompt` |

Rules: a draft not made from a brief (plan editor, plan card) has no defaults set, so its tempo and metre count as stated, matching
the lines `planBriefText` sends. Equality is by value.
