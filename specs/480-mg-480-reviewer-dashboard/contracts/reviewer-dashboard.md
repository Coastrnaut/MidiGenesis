# Contract: reviewer dashboard (`midigenesis/orchestration/reviewer_dashboard.h`, namespace `mg::orch`)

- `Result<ReviewerDashboard> buildReviewerDashboard(ws::WorkspaceService&, SessionService&, std::string_view branch = "main")`
  — errors ws.service.*/ws.store.* (unknown branch); damaged session or critique records are notes. Writes nothing.
- `Status verifyDashboardFindings(const ReviewerDashboard&, const Composition& score)` — every unresolved finding is
  reproduced by the MG-216 critic on `score` (orch.critique.citation on the first mismatch).
- `std::string ReviewerDashboard::text()` — basis sentence first, then counts, coverage, findings, no-longer-flagged,
  not measured; no score, grade or listening wording.
- `std::string_view coverageStatusName(CoverageStatus)` = reviewed_current | reviewed_older | pending | failed | none.

Panel (`src/gui/reviewer_dashboard_panel.h`, `mg::gui::ReviewerDashboardPanel(ws::WorkspaceService&, SessionService&)`):
object names `reviewerDashboardPanel`, `reviewerDashboardBranch`, `reviewerDashboardBasis`, `reviewerDashboardCounts`,
`reviewerDashboardCoverage`, `reviewerDashboardFindings`, `reviewerDashboardNotMeasured`, `reviewerDashboardRefresh` (Alt+U),
`reviewerDashboardStatus`.
