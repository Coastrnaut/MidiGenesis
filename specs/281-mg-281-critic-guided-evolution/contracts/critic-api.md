# Contract: critic-guided evolution API (mg::evo)

- `Result<Critique> critiqueFromJson(const Json&)` — errors `critique.invalid`.
- `Json critiqueToJson(const Critique&)`; `Json critiqueJsonSchema()` (JSON Schema for provider structured output).
- `OperatorPlan critiqueToOperators(const Critique&, const Composition&)` — operators + rejections, finding order.
- `Critique offlineCritique(const Composition&, const OfflineCriticConfig&)` — source "offline".
- `Result<SearchRun> critiqueGuidedSearch(start, plan, cfg, fitness, cancel)` / `Result<SearchRun> randomMutationSearch(start, cfg, fitness, cancel)` — errors `critic.bad_config`, `critic.no_operators`, `critic.cancelled`.
- `Result<AblationReport> runCriticAblation(start, critique, cfg, fitness, cancel)`; `Json ablationToJson(const AblationReport&)`.
