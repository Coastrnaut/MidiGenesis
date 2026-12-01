# Data model: MG-503 Candidate annotations

## AnnotationContent (blob, kind brief, canonical JSON `mg.candidate.annotation/1`)
{schema, note (0..2000 bytes; tab/line breaks only; no key-shaped text), favorite (bool), tags (0..16; each 1..32 of
`[a-z0-9 _-]` after trim and lower-casing; unique; sorted)}.

## Annotation event `candidate.annotation` (subject = candidate's task id)
{schema mg.candidate.annotation.event/1, candidate (record hash), annotation (blob hash), version (1..), actor "user"}.
Identity = event id. Latest version per candidate wins; an empty content is a cleared annotation.

## CandidateAnnotation (read model)
candidate, task, content, version, time, event id, annotation hash, created (false for an idempotent repeat).
