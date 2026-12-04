# Research: MG-664 corpus loader

## R1 Where duplicates live

- Decision: treat result.json `wire.results` and the comparative report's `cells` as duplicate views of wire.jsonl
  calls and cells.jsonl cells.
- Rationale: a survey of the committed evidence (2026-12-04) found result.json results to be exact copies of wire
  results with the same `id` (MG-286 Claude 152 of 334, Qwen 141 of 398 for the last process; MG-375 all), with 0
  conflicts; the report holds 642 cells, of which the LLM-arm and A4 cells repeat cells.jsonl.
- Alternatives: read only the primary files (would leave the duplicates unchecked, so a disagreeing copy would go
  unnoticed).

## R2 Accepted-plan definition

- Decision: X8's (docs/lab/paper/exp/x8_run.py): LLM-arm cell, plan file `mgl/<arm>_<prompt>_<seed>.mgl` exists and
  its sha256 equals the cell's mgl_sha256. X8 counts 54/55/46/28.
- Alternatives: count status ok only (equal here, but would not detect a changed plan file).

## R3 Shipped default output caps

- Decision: Claude 8192, local 16384, from include/midigenesis/ai/model_parameters.h (`kClaudeDefaultRequestOutputTokens`,
  `kLocalReasoningRequestOutputTokens`; qwen/qwen3.8-27b reports reasoning, and its recorded runs spend most output on
  reasoning). Recorded calls ran at caps 400..32768; calls stopped by a cap below the default are censored (true length
  unknown), so the share is reported as bounds.
- Alternatives: local 8192 (the non-reasoning default) — rejected: the recorded model reasons.

## R4 Holdout hash

- Decision: LF-normalised sha256 (committed blob c7073c6f..., equal to preregistration v1); the working-copy bytes
  on a CRLF checkout differ, so normalisation is required.

## R5 Attribute rule

- Decision: a regex rule over the text plus the hints, versioned `r6-attr-1`, extended from X8's KEY_RE with
  ionian/aeolian and the other church modes (P039 states "A aeolian"). Source mark `text` if the text states the
  value, `hint` otherwise.

## R6 Line endings of outputs

- Decision: outputs are written with LF; comparisons and pins normalise CRLF to LF, because the shared checkout uses
  core.autocrlf=true for non-evidence paths.
