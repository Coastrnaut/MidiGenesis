# Data Model: Experiment target card (MG-3626)

## Target card `mg.card/1`
| Field | Rule |
|---|---|
| schema | "mg.card/1" |
| question | 1..512 chars; equals plan.question when the plan sets one |
| writer | claude \| codex \| tool \| hand |
| unit | single \| linked_group (needs plan.groups) |
| terms | 1..2 distinct {metric in profile menu, direction up\|down, minimum > 0} |
| allowed_to_fall | optional, 0..2 terms not named |
| chart_minimum_points | optional, > 0 |
| protections | lead {track = reference lead, hook_locks?}, frozen_fields ⊆ {pitch,start,release,velocity}, optional locked_lanes (lane codes), keep_doublings, kick_bass, locks, stops = "plan" |
| sound | {required: bool, reason (non-empty when not required)}; required needs plan.objective and plan.title |

Menus: funk {melody.motif_recurrence, melody.stepwise_ratio, harmony.scale_alignment, arrangement.role_separation};
industrial adds arrangement.section_contrast. Industrial default locked lanes: METAL, IMPACT.

## Guard binding
`guards` = {profile, sha256}; requires a card; hidden from the editor view.

## Row additions
term_values {metric: value}, points {metric: the term's CHART contribution in points for this row} (absolute), edit_fields [pitch|start|release|velocity], key_status, card_outcome.

## card_outcome
card_sha256, guards_profile ("default" when none), guards_hidden, terms [{metric, delta|null, minimum, met}], edit_fields,
labels[], guards [{id, status pass|fail|open|not_measured, blocking, metric?, why?}], sound required|not_required,
velocity_points, chart_points (points moved per term: row points minus parent points), better (true|false|"pending_sound"), register, midi_gate (industrial).

## Result additions
card_sha256; card_refused (null or reason; non-null empties the shortlist).
