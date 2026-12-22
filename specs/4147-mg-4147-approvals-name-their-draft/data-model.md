# Data model: MG-4147

No stored format change. Written: `draft_source` {revision, hash} on approvals from Approve and partial acceptance (MG-2887
payload). Shown (both commands), only for versions whose metadata names a draft:

| Field | Value |
|---|---|
| `draft` | {`revision`: draft version id, `hash`: draft content hash} |
| `draft_role` | the draft version's agent role (left out when its record cannot be read or names none) |
| `draft_model` | the draft version's provider model (left out when none) |
| `edited` | true when the approved content differs from the draft's |
