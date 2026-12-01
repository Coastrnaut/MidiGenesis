# Contract: plan card (MG-451)

See include/midigenesis/composer/plan_card.h:

```cpp
std::optional<double> estimatePlanSeconds(const mgl::Document& plan);
std::string describeDuration(double seconds);                 // "about 3 min 20 s (estimate)"
Result<PlanCard> buildPlanCard(const mgl::Document& plan, PlanSource source, std::string detachReason = {});  // composer.plan.format
bool advancedMatches(const PlanCard& card, const mgl::Document& plan);
Result<std::optional<PlanCard>> planCardForSong(ws::WorkspaceService& service, std::string_view branch);
Result<PlanCard> planCardFromBrief(const SongBrief& b);       // composer.brief.*, composer.plan.brief, composer.plan.format
```

Panel: `mg::gui::PlanCardPanel(StudioDocument* doc, BriefPanel* brief, QWidget* parent)`; `showStoredPlan()`,
`previewFromBrief()`, `setAdvancedVisible(bool)`, `cardText()`, `advancedText()`, `sourceText()`. Read-only.
