# Data model: MG-329 Workbench bridge

No schema change: candidates are revisions on draft branches.

| Entity | Fields | Rules |
|---|---|---|
| WorkbenchPreview | proposalId, txDigest, baseToken, baseRevision, previewHash, candidateBranch, candidateRevision (optional), saved, saveError, preview (wb::Preview), candidate (envelope) | previewHash = envelope content hash of candidate; saved iff candidateRevision set |
| Candidate branch | name `workbench/<proposal id>-<base sequence>` (suffix `-2`.. on collision), kind draft, forked at baseRevision | one agent_patch revision authored `agent:workbench`, reason "workbench candidate <id>: <title>" |

Lifecycle: preview -> (saved) candidate revision -> approval revision on the working branch (hash equal) | left as is
(rejected or ignored candidates are kept).
