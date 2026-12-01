# Contract: project header (MG-397)

| Mode | Tracker state | Head | Header save | Revision text | Notes |
|---|---|---|---|---|---|
| read-only | any | N | Read-only | Revision N | never Saved / Not saved |
| legacy | - (dirty) | - | Not saved | No revisions (file mode) | no number |
| legacy | - (clean, path) | - | Saved to file | No revisions (file mode) | |
| legacy | - (clean, no path) | - | No changes | No revisions (file mode) | |
| attached | clean | N | No changes | Revision N | tooltip: revision N is saved |
| attached | pending | N | Not saved | Revision N | safe revision N |
| attached | saving | N | Saving... | Revision N | safe revision N |
| attached | saved, token M | any | Saved | Revision M | saved revision M |
| attached | saved, no token | N | Saved | Revision N | saved revision N (head) |
| attached | saved, no token, no head | - | No changes | No saved revision yet | never a bare Saved |
| attached | failed | N | Save failed | Revision N | retry offered; safe revision N; "(retrying)" while saving |
| attached | failed, no head | - | Save failed | No saved revision yet | retry offered |

Provider element: "Offline" when no non-offline route; else badge labels joined with ", " and, when provider jobs are
queued or running, "; <n> provider job(s) running". Drafts element: checkpoint error -> "Draft checkpoint failed: <msg>"; dirty ->
"Drafts not kept yet"; last -> "Drafts kept <hh:mm:ss> UTC"; none -> "No drafts". Song and branch text elided at 40
characters with "..."; tooltip and spoken name complete. Branch element: "<branch> (accepted)" for main,
"<branch> (draft)" otherwise.

The glossary label "Saving" is displayed as "Saving..." (in-progress gerund with ellipsis, S721).
