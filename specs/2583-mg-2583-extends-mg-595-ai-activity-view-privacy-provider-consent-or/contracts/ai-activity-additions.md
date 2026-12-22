# Contract: AI activity additions (MG-2583), extends specs/595-mg-595-ai-activity-view/contracts/ai-activity.md

- `AiActivity::text()` gains, after the song sessions, "Recently cancelled:" with one row per listed session, "  none" when there is
  none, and "  N earlier cancelled session(s)" when more exist.
- `ActivityCost::text()` appends, only when an unknown exists, "Unknown: cost of N attempt(s), token use of M attempt(s); they are not
  counted as zero." and, when no attempt has a known cost, "The cost is unknown." Otherwise byte-identical to MG-595.
- The window's view lists the section "Recently cancelled" (rows link to the session details).
- The status-bar button "aiActivityButton" keeps accessible name "AI activity", tab focus, and opens the view on Space during any
  status message.
- Tests: `backlog.r8_310.ac01` prints `ai_activity_cancel_check: OK`; `test_ai_activity_reach` (QtTest).
