# Data Model: MG-3054 (computed, never stored)

## SongRecoveryReport
| Field | Rule |
|---|---|
| condition, reasons | copied from the scan |
| recovered | given by the caller: the person used Recover |
| readOnly | the service opens the song to read only |
| branchName, branchId, revision, sequence, savedAt | the version the song resumes from |
| failedChecks | "head_not_branch_head", "content_differs" (in this order, only failed ones); empty: it matches |
| newerVersion | read-only open only: the number of a version that another program stored since |
| drafts | keys of the last checkpoint's draft bundle, never the text; an empty bundle has none |
| draftUnreadable | the checkpoint holds something that is no draft bundle |
| interruptedTasks, activeTasks | ids |
| pendingDecisions, pendingProposals | counts; 200 (kRecoveryListLimit) means "at least 200" |
| keptEdits | given by the caller: names of edits that were not saved and are kept (MG-4370) |
| unreadableSessions | error codes, from the new scan field of the same name |
