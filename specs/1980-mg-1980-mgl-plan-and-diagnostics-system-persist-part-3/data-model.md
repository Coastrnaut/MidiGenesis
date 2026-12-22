# Data model: MG-1980

## Request event payload (plan.llm.request), new optional keys

| Key | Type | Rule |
|-----|------|------|
| rejected.turn | int | the turn whose reply was rejected (>= 1) |
| rejected.codes | string array | refusal reason codes in report order, at most kMaxLlmPlanReasons |
| rejected.codes_dropped | int | count beyond the limit (absent when 0) |
| rejected.no_plan | bool | true when the reply held no plan text (absent otherwise) |
| localOnlyDraft | string | draft content hash of the rejected text (absent when no_plan) |

## PlanRejectedTurn (attempt view)

turn, codes, droppedCodes, text, textHash, availability: present | not_in_copy | no_plan.
`PlanAttemptView::rejectedTurns` is in turn order; the final refused turn (status Refused) is appended from the result
event itself (turn = number of requests, codes = its reason codes, text = its `localOnlyDraft` blob); person repairs
(MG-624) never change it.
