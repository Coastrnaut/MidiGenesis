# Contract: what is announced

| Window | Event | Interrupts |
|---|---|---|
| AI panel | answered, declined, result to review, stopped by the person | no |
| AI panel | failed, refused, not kept, stopped by a setting; Send did nothing | yes |
| Brief part | brief received, song ready, stopped by the person | no |
| Brief part | not used, not completed; Send did nothing | yes |
| Batch window | pilot done, all done, paused or stopped by the person | no |
| Batch window | paused or stopped by a limit or fault; Approve or Release refused | yes |
| Claude Code send window | usage shown; which key stops a running send | no |
| Claude Code send window | Send refused, usage not read | yes |
| Regenerate, Vary, Revise | candidates stored, stopped by the person | no |
| Regenerate, Vary, Revise | not created; stored but not listed | yes |
| Composer session | refusal to start, resume, apply or decide | yes |
| Status bar | cost limit reached | yes |

Keys of panels after this change:

| Panel | Alt+R before | Now |
|---|---|---|
| Approval inbox | Reject | Reject Alt+R |
| Candidate decisions | Restore | Reject Alt+R, Restore Alt+Z |
| Task queue | Retry | Retry Alt+Y |
| Generator browser | Reset parameters | Reset parameters Alt+Z |
| Factory Run page | Approve this plan | Approve this plan Alt+W |
| Batch window | Release, Resume | Release Alt+E, Resume Alt+U |
| Run controls | Resume | Resume Alt+U |
| Energy curve | Request generation | Request generation Alt+Q |
