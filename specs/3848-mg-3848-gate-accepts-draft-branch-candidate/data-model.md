# Data model: MG-3848

## evaluate.gate input (additions)
| Field | Type | Rule |
|---|---|---|
| branch | string, 1..128 chars | a branch name of the bound song; excludes session_id/project_id/candidate_id |
| session_id, project_id | as before | required together when branch is absent (handler check) |

## evaluate.gate answer (additions, branch target only)
| Field | Value |
|---|---|
| branch | the branch name gated |
| revision | the branch head's revision token |
| lock_reference | "main" (enum gains "main") |
| promoted | false |
| promotion | "not promoted: only the person can approve this candidate in the studio" |
