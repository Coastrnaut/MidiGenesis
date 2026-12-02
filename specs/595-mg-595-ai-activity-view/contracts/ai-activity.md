# Contract: AI activity (mg_core, `midigenesis/orchestration/ai_activity.h`)

```cpp
namespace mg::orch {
enum class ActivityLinkKind { Task, Session, Approval, Cost, Action };
struct ActivityLink { ActivityLinkKind kind; std::string id, session; };
struct ActivityTask { ...; std::string text() const; };
struct ActivitySession { ...; std::string progressText() const; std::string text() const; };
struct ActivityApproval { std::string title, text; ActivityLink link; };
struct ActivityCost { ...; std::string text() const; };
struct ActivityAction { std::string id, label, state, stateText; ActivityLink link; };
struct AiActivity { now, sessions, settledSessions, approvals, cost, actions, notes; bool empty() const;
                    std::string summary() const; std::string text() const; };
Result<AiActivity> buildAiActivity(ws::WorkspaceService&, SessionService&, const std::vector<std::string>& configuredLabels = {});
}
```

- Reads only; errors only for store failures (`ws.store.*`); unreadable sessions, task cards, results, budget periods
  or action records become notes.
- Progress and summary text contain no percent sign and no time estimate.
- Cost text always says the costs are estimates; with unknown costs the totals say "lower bound".

# Contract: Qt (`src/gui/ai_activity_view.h`)

- `AiActivityView` (`aiActivityView`): `aiActivitySummary`, `aiActivityRefresh`, `aiActivityList`, `aiActivityHint`;
  `refresh()`, `summaryText()`, `detailText()`, `activateRow()`, signal `detailsRequested(ActivityLink)`.
- `AiActivityButton` (`aiActivityButton`): text = summary ("AI: idle", "AI: 1 working, 2 to approve", "AI: no song
  workspace"); click opens the dock and focuses the list.
- `installAiActivity(MainWindow*)`: in the Studio 2.0 shell a dock `dockAiActivity` (hidden until opened); in the
  classic studio a non-modal tool window `aiActivityWindow` (the classic dock set, its View > Panels commands and the
  MG-314 baseline stay unchanged); permanent status-bar button, timer `aiActivityTimer` (5 s, reads only while the
  window is visible), detail routing.
