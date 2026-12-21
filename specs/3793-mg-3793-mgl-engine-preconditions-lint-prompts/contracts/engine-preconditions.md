# Contract: MG-3793

## Lint
`LintReport lintPlan(const Document&, const LintOptions& {.engineCells = true})` adds errors `lint.engine.precondition`
(one per failing track/section/engine, not for cells already `lint.register.engine_minimum`); `rulesRun` gains the id only
when at least one is reported. Default options: unchanged behaviour, no compile.

## CLI
`midigenesis mgl validate PLAN --lint [--json]`: the lint runs with engineCells; output format unchanged; exit 5 when only
lint errors exist (unchanged rule).

## MCP `mgl.lint`
Findings gain the rule's entries (track and section filled); MG-1258 engine-stage errors are kept unchanged. Schemas
unchanged. CLI text: an `mgl.compile.engine_failed` line on the same track line as a rule finding is left to the lint line.

## Prompt
`plan.ranges` v1 catalogue entry; `std::string orch::planRangesText()`; plan prompt version 4 (`PlanPromptOptions::version`, default
stays 2) = plan.system v2 + the lint-clean model reference (MG-3792) + the block.

## CLI `studio song create --plan-prompt N`
N 1..4, needs `--provider mock:|replay:` and a flow without a plan; otherwise exit 2, `studio.usage.plan_prompt` (a value that is not
a whole number: the parameter check, exit 2), nothing saved or sent. Result field `plan_prompt` only when the option is given.
