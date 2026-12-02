# Contract: AI song creation flow (MG-592)

## Core (`midigenesis/composer/ai_song_flow.h`, mg_core)
- `AiFlowStep { Brief, Plan, Review, Generate, Approve }`, `aiFlowStepName`, `aiFlowStepLabel`, `aiFlowStepNumber` (1..5).
- `Result<AiFlowSnapshot> flowSnapshot(ws::WorkspaceService&, std::string_view branch)`: read-only.
- `Result<std::string> generationPlanText(std::string_view proposedMgl, const orch::PlanDraft& reviewed)`: errors `composer.flow.mgl`, `composer.flow.plan`.

## GUI (`src/gui/ai_song_flow.h`)
- `AiSongFlow`: `begin()`, `askForPlan()`, `continueOffline()`, `approvePlan()`, `cancel()`; seams `setProviderSource`, `setBriefSource`, `setSessionsSource`, `setReviewSource`; `noteFallbackShown()`; signals `stepChanged`, `statusChanged`, `planReady(draft, mgl, source)` (after storage), `fallbackRequired(reason)`, `generationStarted`.
- `AiSongFlowPanel`: objects `aiSongSteps` (status), `aiSongStatus` (status), `aiSongPrimary`, `aiSongOffline` (visible only when announced), `aiSongCancel`.
- `StudioShell::composeWithAi()` / `MainWindow::composeWithAi()`: entry point for the start screen (MG-586), menus and palette.
- `ComposerSessionService::startFromPlanText(QString, StartParams)`, `ComposerSessionService::grantProvider()`.
- `PlanCardPanel::showProposedPlan(QString mgl, QString source)`.

Invariants: no plan is requested before the brief is saved; `planReady` follows the stored result; the offline plan requires an announced and shown fallback; approval refuses a plan whose generation MGL does not validate before storing anything; reopening never sends.
