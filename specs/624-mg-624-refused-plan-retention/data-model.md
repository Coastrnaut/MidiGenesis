# Data model: Refused plan retention (MG-624)

All records use existing tables; new JSON fields are optional so older events read unchanged.

## plan.llm.result event (MG-593, extended)
- `status = "refused"` gains `localOnlyDraft`: content hash of the `draft` blob holding the extracted MGL text of the
  last refused reply (absent when the reply had no MGL). Blob written in the same transaction.
- Other statuses unchanged.

## plan.llm.repair event (new, schema `mg.plan.llm/1`)
- `attempt` (id of the refused attempt), `actor = "user"`, `localOnlyDraft` (hash of the edited text, `draft` blob),
  `ok` (bool), `reasons` (bounded, as result reasons), when ok: `provenance` (the attempt's provenance with
  `mglHash`, `draftHash` of new `brief` blobs and `personRepaired = true`).

## PlanAttemptView (extended)
- `refusedMgl` (text of the newest local-only draft of the attempt), `refusedMglHash`, `refusedMglMissing` (hash
  recorded but blob absent, e.g. in an archive copy), `repairs` (count).
- After an ok repair: `status = proposed`, `draft`, `mgl`, provenance `personRepaired = true`.

## PlanProvenance (extended)
- `personRepaired` (bool, serialized only when true).

## Backup / archive
- Exclusion name `local_only_drafts` (constant `kLocalOnlyDraftsExclusion`).
- `BackupRequest::includeLocalOnlyDrafts = true`; `ArchiveRequest::localDrafts = ArchiveLocalDrafts::Excluded`.

## State transitions
refused --(person repair, invalid)--> refused (new reasons, new text)
refused --(person repair, valid)--> proposed (personRepaired) --(approve)--> adopted (unchanged MG-593 path)
