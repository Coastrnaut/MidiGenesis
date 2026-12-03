# MG-595 AI activity view - research note

Sources (register: docs/lab/engineering/research/sources.json, docs/lab/engineering/research/source-register.md): S1062, S1063, S1064, S1065.

| Source | Claim used (paraphrase) | Decision | Test |
|---|---|---|---|
| S1064 NN/g, Visibility of system status | Keep people informed of what is going on; surface backstage state that affects decisions; explain state changes. | One view of tasks working now, open sessions, approvals, contextual actions needing attention and recorded cost, from durable records only. | `core.ai_activity` |
| S1065 Microsoft, progress controls | Determinate progress only when the end is known; otherwise indeterminate plus text. | Progress is counted ("N of M tasks finished" and per-state counts), never a percentage or time estimate. | `core.ai_activity` (no percent or estimate words) |
| S1063 Qt, QStatusBar | Permanent widgets sit at the right and are never hidden by temporary messages. | A permanent "AI: ..." status-bar button opens the view in one step. | `test_ai_activity_view` |
| S1062 HAX G11 | Let people see why the system acted. | Every row links to its details (task cards, inbox, cost view). | `test_ai_activity_view` |

## Limitations

- Guidance sources, not studies of music software; automated checks are not user research.
- Cost numbers are the MG-463 estimates from the person's prices and recorded usage; the provider's bill is not known.
- The final home (Studio tab) is decided by MG-584; the dock and button are installed by one call so they can move.
- Interim placement (FR-008): the Studio 2.0 shell docks the view (`dockAiActivity`); the classic studio opens it in a
  tool window (`aiActivityWindow`) so the classic dock set and its checked View > Panels commands stay unchanged.
