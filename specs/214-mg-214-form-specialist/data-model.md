# Data Model: MG-214 Form specialist

## FormSection

| Field | Type | Notes |
|---|---|---|
| label | string | section label |
| bar | int | first bar, 1-based |
| bars | int | length |
| energy | double | declared |
| density | double | pitched notes per bar |
| similarities | map label -> double | to each earlier non-empty section with a known value |
| role | string | theme, return, development, contrast, empty, unknown |
| reference | string | best earlier section for return/development ("" otherwise) |
| letter | string | scheme letter, `'` for development, `-` for empty |
| exactReturn | bool | events equal with absolute pitches |

## FormConstraint

| Field | Type | Notes |
|---|---|---|
| kind | FormConstraintKind | Return, Contrast, Development, Climax |
| section, reference | string | reference unused for Climax |
| status | string | met, violated, unknown |
| similarity | double or -1 | measured value (-1 unknown) |
| origin | string | "scheme" or "request" |
| detail | string | explanation |

## FormFinding

code (`form.no_return`, `form.no_contrast`, `form.no_climax`, `form.early_climax`, `form.constraint`,
`form.constraint_unknown`), severity, bar, section, tracks, explanation.

## FormReview

sections, scheme, climax, constraints, findings, metrics (known form/longform values), summary, commentary,
provenance, error (`orch.form.no_sections`).

## FormRequest / FormCandidate / FormResult

Request: device (return, contrast, development, climax), section, reference, track, candidates (1..8), strategies
(optional explicit list).

Candidate: id, device, strategy, seed, similarity (after), confirmed, internalReturn, metrics, score, rationale,
transaction (contrast, development) or plan (return, climax), source "offline".

Result: candidates (score desc), dropped reasons, error (`orch.form.bad_request`, `orch.form.locked`,
`orch.form.infeasible`), provenance.

## State transitions

Candidate -> `formProposal` -> MG-202 pending (Transaction or PlanRevision, author `form_specialist`) -> user approval
-> new snapshot. Nothing is applied by the role.
