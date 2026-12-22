# Contract: draft source of an approval (MG-2887)

Amends specs/378-* (MG-378 attribution; additive, that folder is not edited).

- `ChangeRequest::draftSource` (optional `RevisionId`). Refusals (stage and commit agree), nothing stored:
  `ws.service.draft_source` when the kind is not approval, or when the version does not exist.
- Commit record key `draft_source` = `{"revision": id, "hash": envelope hash}`, written only when set.
- `RevisionMetadata::draftSource` (`DraftSource{revision, hash}`) and `editedBeforeApproval` (hash differs from
  `resultHash`).
- Reader: the key is known; it must be an object of exactly these two strings with a valid revision id and the operation
  approval; when the named version exists its envelope hash must equal the stored hash. Otherwise the record is damaged
  (`revisionMetadata` reports the existing mismatch error).
