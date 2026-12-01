# Contract: candidate annotations (`midigenesis/orchestration/candidate_annotations.h`, namespace `mg::orch`)

- `validatePersonText(text, maxBytes, allowLines, code)` — Status; refuses over-long text, control characters (tab and
  line breaks allowed only with `allowLines`) and key-shaped text with the given error code.
- `normalizeAnnotation(content)` — orch.annotation.note, orch.annotation.tag, orch.annotation.tags.
- `saveCandidateAnnotation(song, ids, recordHash, content, actor, at)` — orch.annotation.not_permitted,
  ws.service.read_only, normalize errors, cand.*, ws.store.*. Identical to the latest version: returns it, created = false.
- `clearCandidateAnnotation(song, ids, recordHash, actor, at)` — saves empty content.
- `candidateAnnotation(song, recordHash)` -> optional latest; `annotationHistory(song, recordHash)` oldest first;
  `taskAnnotations(song, task)` latest per candidate; `candidatesWithTag(song, task, tag)`; `favoriteCandidates(song, task)`.
  Damaged records: orch.annotation.record.
- Nothing here writes a revision, branch, candidate, task, decision or proposal, or contacts a provider.
