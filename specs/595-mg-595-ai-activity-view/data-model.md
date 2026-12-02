# Data model: MG-595 AI activity view (read model; nothing stored)

| Entity | Fields | Source |
|---|---|---|
| ActivityLink | kind (task, session, approval, cost, action), id, session | derived |
| ActivityTask | session, task, key, role, state, region (+ MG-469 reason), provider, model, mock, dispatchIntent | MG-468 TaskCard, MG-469 taskProgress |
| ActivitySession | session, mode, status, branch, label (brief first line, <= 80 chars), total, finished (succeeded + cancelled), running, waiting, failed, queued (queued + ready), uncertain, interrupted, accepted / rejected / waiting results | MG-359 SessionView, MG-475 ResultSummary |
| ActivityApproval | title, text | MG-454 InboxItem |
| ActivityCost | label, budgetExists, attempts, open, uncertain, unknown-cost attempts, requests, tokens, known cost (micros), currency, totals text | MG-463 CostTokenView |
| ActivityAction | id, label, state (interrupted / uncertain), state text | MG-594 ContextActionView |
| AiActivity | now[], sessions[], settledSessions, approvals[], cost?, actions[], notes[]; summary(), text() | all above |

Rules: open = active, paused, interrupted; settled = open with every task succeeded or cancelled (counted, not listed);
summary = "idle" when nothing is recorded, else "<n> working, <n> to approve, <n> uncertain" (non-zero parts) or
"<n> open sessions".
