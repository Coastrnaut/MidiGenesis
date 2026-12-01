# Implementation Plan: MG-503 Candidate annotations

**Branch**: `503-mg-503-candidate-annotations` (worktree branch `worktree-agent-a3ec55a21e8212cf4`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free annotations in `mg_core` (`include/midigenesis/orchestration/candidate_annotations.h`,
`src/orchestration/candidate_annotations.cpp`). `normalizeAnnotation` validates and normalizes a note (<= 2000 bytes,
line breaks and tabs only, no key-shaped text), a favourite flag and up to 16 tags (trimmed, lower-cased, unique,
sorted; 1..32 of `[a-z0-9 _-]`). `saveCandidateAnnotation(song, ids, record, content, actor, at)` (person only, writable
workspace, candidate loadable and hash-verified) stores the canonical annotation JSON (`mg.candidate.annotation/1`) as a
brief blob and one `candidate.annotation` event (subject = the candidate's task; payload {schema, candidate, annotation
hash, version, actor}) in one store transaction; identical content to the latest version stores nothing. Readers
(`candidateAnnotation`, `annotationHistory`, `taskAnnotations`, `candidatesWithTag`, `favoriteCandidates`) rebuild from
events and verify each blob hash. No revision, branch, candidate, task or decision is touched. `validatePersonText` is
the shared text rule reused by MG-504/MG-505. The undocked Qt `CandidateAnnotationPanel` edits one candidate's
annotation and filters a task's candidates.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-363 `loadCandidate`/`listCandidates`, workspace store events and blobs, `ws::contentHash`,
MG-361 `buildTaskContextFor` (privacy check in the test).

**Storage**: blobs (kind brief) + events; no migration.

**Testing**: `core.candidate_annotations` (Qt-free) on the session mode fixture with three candidates: validation table
(note size, control characters, key-shaped text, tag rules, tag count), person-only, unknown candidate, save/version/
idempotent repeat/clear, history, tag and favourite filters, nothing else changed (branch heads and tokens, revision
count, candidate records, candidate music bytes, tasks), role context of the task contains no annotation text, reopen,
read-only refusal with reads working, damaged annotation blob reported. `test_candidate_annotations_sqlite`
(workspace_qt): save on a real song file, close, reopen (also read-only) and list identical annotations.
`test_candidate_annotation_panel` (offscreen).

**Constraints**: Qt-free, no network; person-owned records.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass. |
| VII Personal data stays local | Pass: no network path; excluded from role context. |
| Studio 2.0 (single workspace service; annotations never mutate music) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/candidate_annotations.h, src/orchestration/candidate_annotations.cpp
src/gui/candidate_annotation_panel.{h,cpp}
tests/core_standalone/candidate_annotations_check.cpp, tests/candidate_feedback.cmake,
tests/workspace_qt/test_candidate_annotations_sqlite.cpp, tests/gui/test_candidate_annotation_panel.cpp
docs/round3/research/mg-503-candidate-annotations.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

One store write transaction per save (blob + event); reads use one read snapshot. UI thread only.

## Complexity Tracking

None.
