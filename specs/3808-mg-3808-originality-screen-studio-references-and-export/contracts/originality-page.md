# Contract: the page "Originality" (MG-3808)

| Control | Object name | Rule |
|---|---|---|
| Name | `originalityName` | empty: the file name without its ending |
| Approval | `originalityApproval` | "My own work" or "Approved for this use" |
| Approved by | `originalityApprover` | needed for "Approved for this use" |
| Version | `originalityVersion` | optional |
| Add reference file... | `originalityAdd` | refusals are shown in the status line |
| Remove | `originalityRemove` | removes the chosen row |
| Mode | `originalityMode` | top, all_voice, combined |
| Run screen | `originalityRun` | off without a reference, without a song and while it runs |
| Reference table | `originalityReferences` | after a run, as in the report |
| Result | `originalityResult` | read-only text |
| Status | `originalityStatus` | one sentence |

The result text has: the outcome; for each hit the reference, the overlap and, where located, the bars in the song and
in the reference; the spans of the mode `combined`; the record of each reference; the error rates with their basis; the
statement of the screen.

`MainWindow::exportBundleTo` writes `originality_screen.json` from the chosen references, unless its caller passes
references of its own. The page says that this file always uses the mode `top`.
