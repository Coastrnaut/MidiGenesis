# Data Model: MG-3054 (computed, never stored)

## RecoveryReport
| Field | Rule |
|---|---|
| condition, reasons | copied from the scan |
| recovered | true when built after Recover; false for a read-only or clean open |
| branch | name and id |
| head | revision id, sequence, createdAt (UTC ms) |
| headIsBranchHead | fresh branch record head == scan head id |
| contentMatches | envelopeHash(head envelope) == stored envelopeHash |
| matches | headIsBranchHead && contentMatches |
| failedChecks | "head_not_branch_head", "content_differs" (in this order, only failed ones) |
| outside | draft (0 or 1), interruptedTasks (ids), activeTasks (ids), pendingDecisions (count) |
