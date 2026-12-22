# Data model: MG-2887

## DraftSource (new)
| Field | Meaning |
|---|---|
| revision | the draft version the approval came from |
| hash | that version's envelope hash at approval |

## ChangeRequest (changed)
- `draftSource`: optional version id; kind approval only; must exist.

## RevisionMetadata (changed)
- `draftSource`: optional DraftSource.
- `editedBeforeApproval`: true when `draftSource.hash != resultHash`; false without a draft source.

## Commit record (changed, optional key)
`"draft_source": {"hash": "<hash>", "revision": "<rev id>"}` only on approvals that name a draft.
