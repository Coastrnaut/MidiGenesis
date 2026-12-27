# Contract: what is announced

| Window | Event | Interrupts |
|---|---|---|
| AI panel | answered, declined, result to review, stopped by the person | no |
| AI panel | failed, refused, not kept, stopped by a setting or the cost limit; stopped by the person but the answer that came isn't saved; Send or Apply did nothing | yes |
| Brief part | brief received, song ready, stopped by the person, song written offline | no |
| Brief part | not used, not completed; Send or Apply did nothing, or the result isn't saved | yes |
| Batch window | pilot done, all done, paused or stopped by the person, also between two steps | no |
| Batch window | pilot ended with missing songs; paused or stopped by a limit or fault; Approve, Release, Resume or Stop refused | yes |
| Claude Code send window | usage shown; which key stops a running send | no |
| Claude Code send window | Send refused, usage not read | yes |
| Regenerate, Vary, Revise | candidates stored, stopped by the person | no |
| Regenerate, Vary, Revise | not created; stored but not listed; some answers refused or missing; Open approvals still can't list them | yes |
| Composer session | refusal to start, resume, apply or reject; a decision that isn't saved | yes |
| Composer session | refused AI change, with its role, instead of the line above | yes |
| Status bar | "; AI panel: cost limit reached" | not announced: the AI panel says it |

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
| Question whether files are replaced | Replace files | Replace files Alt+F |
| Private marks | Remove it | Remove it Alt+M |
| Storage window | Remove previewed permanently | Remove previewed permanently Alt+V |
