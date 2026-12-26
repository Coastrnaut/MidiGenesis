# Data model: MG-4765

## The resume record (`mg.composer.resume/1`), draft `composer.resume` in the song folder

| Field | Type | Meaning |
|---|---|---|
| `model` | text | the model that works on the run; absent: an older record, or a run without AI |
| `provider` | text | the kind of provider: `claude`, `local-compatible`, `mock`; absent as above |
| `earlier_models` | list of `{model, provider}` | the models that worked on this run before, oldest first; an entry with empty names stands for a model that an older record did not name; absent when there is none |

- Written with the record at the start of a run part, before the first request (FR-001), and carried through every later save.
- `model` is `unreported` when the caller of the run named none. It never counts as the same model; the question calls it
  "a model without a name". In the studio every caller names one.
- The schema name stays: older programs ignore the fields, and this program reads records without them (FR-008).
- No address, key, account or text (FR-011).

## A stored answer (`toolloop.turn_answered`), an event in the song folder

| Field | Type | Meaning |
|---|---|---|
| `model` | text | the model that gave the answer; absent: stored before this feature, then the model in the run's record counts |
| `provider` | text | the kind of provider, as in the resume record |

The event of a failed request (`toolloop.turn_failed`) gets `http_status`; a refusal by the provider (4xx) may be sent again at Resume.

## Comparison at Resume

| The run used AI | Record | Now | Result |
|---|---|---|---|
| yes | any | no AI, no consent, or a paid model without a price | not resumed (FR-007) |
| yes | same name and kind | | goes on, no question |
| yes | other name or kind, or `unreported` | | the question |
| yes | no model | any | the question, which says that the record names none |

After it, for each role with a stored answer: the same request now: the answer is used; another request: the question of FR-013.
The same for a role whose request was sent without a stored answer (not refused by the provider). Calls left = the limit in the role's first `toolloop.started`
minus the counted requests of all its generations; 0: no question, not resumed (FR-016).

A role's requests of one run (ruling 412):

| The request that fits now | Another request of the role | Result |
|---|---|---|
| all answered | any | the stored answers are used |
| partly answered or none | nothing sent later | stored turns are used, then it goes on |
| partly answered or none | something sent later | stored turns are used; the question before the next request |
| any but all answered | Abandon | not asked again |
| any but all answered | a lost answer | the person decides first |

New optional field in `toolloop.started`: `max_tokens`, the output limit of the role's first request. A request that ended without an answer and wasn't refused by the
provider (`failedTurn`) is derived from the records; the decision about it is stored as for a lost answer.

Names are compared without the spaces around them, otherwise byte for byte.
