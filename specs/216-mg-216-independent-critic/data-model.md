# Data Model: MG-216 Independent critic

## CriticInput

score (Composition), constraints (intent constraints), context (explicit strings, at most 8 of at most 2000 bytes).

## CriticOptions

metrics (registered ids; empty = MG-281 default set; no duplicates), flagThreshold (0, 1], default 0.15),
maxFindings (1..64, default 64).

## CriticFinding

| Field | Notes |
|---|---|
| id | `<metric>@<kind><index>`, at most 64 characters |
| area | melody, rhythm, harmony, arrangement, expression |
| metric | registered id |
| kind | bar, track, phrase |
| bar, bars | first bar (1-based), number of bars |
| track, trackIndex | for track findings |
| value, typical, deviation | normalized 0..1 scale; typical = value - deviation |
| severity, confidence | 0..1 |
| noteIds | supporting notes, at most 32 |
| locked | the region cannot be revised |
| suggestedRole | a built-in role id |
| text, suggestion | at most 500 characters each; measurement wording only |

## CriticUnknown

metric, reason.

## CriticReport

findings, unknowns, metrics, inputs, context, basis, summary, commentary, provenance, truncated, error
(`orch.critic.bad_options`, `orch.critic.empty_score`).
