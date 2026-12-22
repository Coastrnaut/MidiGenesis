# Contract: findings revision link (MG-2526)

- `FindingsView::revision`, `FindingsView::token`: set by `buildFindingsView` from the branch head it read.
- `NavigationTarget::revision`: equals the view's revision for every finding of a view.
- `Result<NavigationTarget> resolveFindingAt(ws::WorkspaceService& song, std::string_view revision, const AgentFinding& f)`:
  resolves `f` (track, bar, bars, noteIds as recorded) on that revision's score; errors are `snapshotAt`'s; stores
  nothing.
- `Result<bool> findingsViewStale(ws::WorkspaceService& song, const FindingsView& view)`: true when the head token of
  `view.branch` differs from `view.token`; errors are `snapshot`'s; stores nothing.
- `AgentFinding::text`, `FindingsView::text`, `NavigationTarget::text`: unchanged.

Check program `mg_core_tests findings_revision_link_check <mode>` prints:
- `findings_revision_link_check: OK link (<n> findings re-resolved equal at the view revision, head shows the note missing, stale set then cleared)`
- `findings_revision_link_check: OK planted (head resolver caught)`
