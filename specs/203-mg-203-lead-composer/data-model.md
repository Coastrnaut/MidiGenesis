# Data model: MG-203 Lead composer

## CompositionBrief

| Field | Rule |
|---|---|
| text | optional free text, compiled locally (MG-064); never sent to a provider; artist/song markers refused |
| genre | preset id or display name (case-insensitive) |
| mood | free word; mapped words listed in spec Clarifications |
| tempo | 20..300 BPM |
| key | tonic pitch class + scale name known to the theory library |
| meter | numerator 1..32, denominator 1/2/4/8/16/32 |
| durationSeconds | 2..1200 s, giving at least 4 bars |
| form | section types (lowercase words: intro, verse, chorus, bridge, build, breakdown, climax, outro, theme) |
| energy | arch, build, wave, steady, late_climax |
| exclude | track roles to leave out |
| title | optional; default "<Genre> study" |

## LeadPlan

title, genre id, mood, mood mapping text, tempo, key, meter, energy shape, target bars, total bars, target and
planned seconds, climax section index, sections (`PlannedSection`: name, type, narrative role, start bar (0-based),
bars, energy, energy_to, tension, harmony name, cadence, narrative sentence), ensemble track names, MGL plan, user
constraints (hard, owner "user"), lead constraints (soft, owner "lead_composer"), notes (decisions, conflicts),
provenance.

## Constraint ids and value formats

| id | kind | value |
|---|---|---|
| genre | genre | preset id |
| mood | mood | word |
| tempo | tempo | BPM number, e.g. "128" |
| key | key | "<tonic> <scale>", e.g. "D minor" |
| meter | meter | "N/D" |
| duration | duration | seconds, e.g. "300" |
| form | form | space-separated section types |
| energy_shape | energy | shape name |
| exclude_<role> | exclude | role name |
| narrative | narrative | lead only: "NAME role; ..." (at most 500 bytes) |

User constraints use these ids. Lead constraints use the same ids for fields the brief left open, plus `narrative`.

## ConstraintCheck

id, status (satisfied | violated | recorded), explanation.

## Provenance (role.h)

role, source (offline | mock | model), provider, model, calls, token usage, fallback reason, `label()`.

## Error codes

`orch.lead.unknown_genre`, `orch.lead.artist_reference`, `orch.lead.bad_duration`, `orch.lead.bad_tempo`,
`orch.lead.bad_meter`, `orch.lead.bad_key`, `orch.lead.bad_form`, `orch.lead.no_roles`, `orch.lead.invalid_plan`
(internal: the generated plan failed MGL validation).
