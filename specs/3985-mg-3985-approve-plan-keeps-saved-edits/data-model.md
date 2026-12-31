# Data model: MG-3985

## `plan.revision` event

| Field | Before | Now |
|---|---|---|
| `aiPlan` | - | text, optional: the id of the AI plan (planning attempt) that the plan was made from. Written only in the first revision of a plan and only when it is known. |

Readers: a missing field, or one that isn't text, means "not known". `PlanRecord::aiPlan` holds the value for the plan. An older
program ignores the field.

## State of the Plan editor for the AI plan in review

| State | Condition |
|---|---|
| unchanged | belongs to it, not stored, form as filled |
| changed | belongs to it, not stored, form differs |
| saved | belongs to it, stored as a draft, form as stored |
| saved and changed | belongs to it, stored as a draft, form differs |
| rejected, started | belongs to it, but its stored status forbids use |
| unreadable | the plan saved last for it, or the history, can't be read |
| other | everything else |

Changes of state: Save turns "changed" into "saved", also from "rejected"; a refused Save changes nothing. Reject and Start session give
"rejected" and "started". New plan, a plan from the brief and a stored plan with no or another id give "other".
