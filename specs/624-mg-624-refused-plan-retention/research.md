# Research: Refused plan retention (MG-624)

Evidence: `docs/lab/p1/RESULTS.md` (F-P1-2, EP-26), `docs/lab/engineering-plan.md`,
`docs/round5/research/song-craft-register.md` (MG-624 row: S313 error diagnosis and recovery, S414 provider-side
retention is separate from local drafts). No new external sources were needed (no S1200-S1209 IDs used).

## D1 Where the text is kept
- Decision: a `draft` blob referenced from the `plan.llm.result` event (`localOnlyDraft` = content hash), written in the
  same store transaction.
- Rationale: plan attempts are workspace-wide event folds (MG-593); one transaction keeps the text and reasons
  consistent; content addressing dedupes; `draft` blobs are already counted as drafts by the storage budget.
- Alternatives: checkpoint draft bundle key (per branch, archived as one blob so it cannot be excluded alone);
  a new table and migration (heavier, collides with other Round 5 migrations); the transcript vault (opt-in and
  encrypted; refused plans would vanish when transcripts are off).

## D2 Archive exclusion
- Decision: named exclusion `local_only_drafts` applied to the snapshot copy: delete draft blobs whose hash is an
  event payload's `localOnlyDraft` and that no checkpoint references. `ArchiveRequest::localDrafts` defaults to Excluded;
  `BackupRequest::includeLocalOnlyDrafts` defaults to true. The name is listed in the backup manifest's `excluded`.
- Rationale: mirrors the transcript exclusion (MG-355) without changing the archive manifest schema.
- Alternatives: dropping the text at archive import (the file would still carry it); a manifest flag (format change).

## D3 Repair
- Decision: `SongSessionPlanner::repairRefused(attempt, text, base, actor)`: person only; refused attempts only; text
  1..64 KiB; `checkLlmPlanReply` locally; `plan.llm.repair` event with the edited text as local-only draft and the new
  reasons; valid -> plan and draft blobs stored, status proposed, provenance `personRepaired = true`.
- Rationale: the existing review/approval path applies; provenance stays honest.
- Alternatives: save the edit only in the MGL editor draft (no route back into the AI song flow).

## D4 Which reply
- Decision: the last refused reply (its reasons are the stored ones). No raw reply is stored.
