# Contract: adherence instrument (MG-668)

Canonical tolerance table: docs/lab/engineering/rounds/round6/contracts/adherence.md (written by this feature).

## Studio command

```text
midigenesis_ws studio adherence --plan PLAN [--brief BRIEF.json] (--score FILE | --input FILE | --project DIR) [--json]
midigenesis_studio_core studio adherence --plan PLAN [--brief BRIEF.json] (--score FILE | --input FILE) [--json]
```
Params (closed): `plan` (required string), `brief` (string), `branch` (string). Result: the report object of
data-model.md plus `inputs: {plan: {file, sha256}, brief?: {file, sha256}}`. `result.outcome` pass|fail, exit 0.
Errors: `studio.usage.params` 2, `studio.usage.song` 2, `studio.io.plan`/`studio.io.brief` 3, `studio.parse.brief` 4,
`studio.validation.plan` 5. No alias in `midigenesis`.

## MCP `evaluate.adherence`
New optional input `plan` (MGL text, <= 256 KiB). Without `plan`: unchanged (exactly one of `brief`/`mgl`). With
`plan`: zero or one of `brief`/`mgl`; output gains `instrument` (same report, no `inputs`). Errors keep the tool's
`isError` convention with the core code in the text (`adherence.plan.*`, `adherence.brief.*`).

## Field rules
| field | plan vs brief | score vs plan | margin unit |
|---|---|---|---|
| tempo | |plan-brief| <= 0.5 | promptAdherence tempo item | BPM, actual - requested |
| metre | equal | promptAdherence meter item | quarter notes per bar, actual - requested |
| key | declared tonic + mode family equal | notes-only estimate vs plan key | semitones, signed shortest (-5..6) |
| length | |bars diff| <= 1 (seconds: within one bar) | |bars diff| <= 1 | bars (or seconds) |
| sections | count and bars equal | evaluateStructureAdherence section.exists/bars + count | sections, actual - requested |
| chords | - | each plan chord equals score chord at its tick | mismatching chords |
