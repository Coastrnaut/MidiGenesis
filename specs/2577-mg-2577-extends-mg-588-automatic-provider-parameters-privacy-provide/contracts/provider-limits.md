# Contract: MG-2577 read models (mg_core, include/midigenesis/ai/model_parameters.h)

- `inline constexpr std::int64_t kPlannedRequestInputTokens = 2000;`
- `ContextFit contextFit(const DerivedParameters& p, std::int64_t plannedInputTokens = kPlannedRequestInputTokens);`
- `std::string contextFitStateName(ContextFitState)`: fits | too_small | unknown
- `std::vector<LimitView> limitsView(const DerivedParameters& p);` two rows, context window then model output maximum.

Panel (`mg::gui::ProviderParametersPanel`): `void setPlannedInputTokens(std::int64_t)`; after refresh() and apply(), when
contextFit is too_small, message() holds the warning (after any apply message, on its own line).
