# Contract: loop counts and the repeat-fail stop (MG-1958)

## Core (mg_core)
- `LoopRun::counts` (LoopCounts), set on every completed run; `LoopRun::toJson()` adds `counts`.
- `LoopOptions::briefId` (string, default "").
- `StopRules::repeatFail` (std::optional<int>, 2..64); rule name `repeat_fail`, checked after `cancelled`.
- `std::vector<BriefLoopCounts> sumLoopCountsByBrief(const std::vector<LoopRun>&)`; pure, sorted by brief id.

## Studio CLI `auto run`
- `--stop` JSON accepts `repeat_fail` (integer 2..64) beside patience, margin and max_iterations; other values exit 4
  with orch.auto.loop.options.
- Outcome list gains `repeat_fail`.
- The result (and the run_end summary) gains `counts` {brief, refused, limit_stop, repeat_fail_stop, repeat_fail}.
- Brief id: SHA-256 hex of the `--brief` file text, else of the `--plan` or `--mock-script` file text.
- Still offline or mock only; no provider, no spend. Turning the option on in a paid lane is a PM or owner decision.

## Note (analysis U1)

The option is a stop rule of the rule policy (`RuleStopPolicy`, the policy `auto run` uses). The fixed-iterations default
policy has no rules and is unchanged; its runs record `repeat_fail` null.
