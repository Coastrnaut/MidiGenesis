# Data model: MG-452 Plan editing

## PlanBrief
| Field | Type | Rule |
|---|---|---|
| prompt | text | <= 16384 bytes (MG-359 brief limit), UTF-8, no control characters except tab/newline |
| genre, mood, key | text | <= 64 bytes each, single line |
| tempoBpm | int | 20..300 |
| meterNumerator / meterDenominator | int | 1..32 / one of 1, 2, 4, 8, 16, 32 |
| targetSeconds | int | 0 (unspecified) or 1..3600 |
| instruments | list of text | <= 32 items, each 1..64 bytes, unique (ASCII case-insensitive) |
| constraints | list of text | <= 32 items, each 1..500 bytes |

## PlanSection
label 1..64 bytes, single line, unique (case-insensitive); bars 1..kMaxPlanBar; 1..64 sections; total bars <= kMaxPlanBar.
Bar ranges are contiguous: section i starts after section i-1.

## PlanDraft
name 1..64 bytes; brief; sections; songKinds (subset of form, harmony, motif, review); sectionKinds (subset of bass,
rhythm, orchestration, expression). At least one kind enabled. Canonical JSON schema `mg.plan.draft/1` with sorted keys.

## PlanDiagnostic
code (`plan.<field>`), field path (e.g. `sections[2].label`), message, severity error|warning.

## PlanPreview
valid; diagnostics; ranges (label, fromBar, toBar); totalBars; estimatedSeconds (double); graph (TaskGraph); text.

## Durable records
- Blob kind brief: canonical draft JSON. Hash = content hash.
- Event `plan.revision` (subject = workspace id): {schema mg.plan.event/1, plan, revision (n), hash, parent (hash|null),
  name, source {plan, hash} (first revision of an alternative only), actor "user"}.
- Event `plan.decision` (subject = workspace id): {schema, plan, choice reject|start, revisionHash, rationale, session
  (start only), actor "user"}.

## Plan status (fold of events in order)
draft after a revision; rejected when the newest record is a reject of the head; started once a start is recorded
(final). Damaged when a revision blob fails its hash (listed, not loadable).
