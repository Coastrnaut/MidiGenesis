# Contract: MG-3793

## Lint
`LintReport lintPlan(const Document&, const LintOptions& {.engineCells = true})` adds errors `lint.engine.precondition`
(one per failing track/section/engine, not for cells already `lint.register.engine_minimum`); `rulesRun` gains the id only
when at least one is reported. Default options: unchanged behaviour, no compile.

## CLI
`midigenesis mgl validate PLAN --lint [--json]`: the lint runs with engineCells; output format unchanged; exit 5 when only
lint errors exist (unchanged rule).

## MCP `mgl.lint`
Findings gain the rule's entries (track and section filled); MG-1258 engine-stage errors are kept except
`mgl.compile.engine_failed` errors whose track and section a `lint.engine.precondition` finding covers. Schemas unchanged.

## Prompt
`plan.ranges` v1 catalogue entry; `std::string orch::planRangesText()`; `PlanPromptOptions::ranges`.
