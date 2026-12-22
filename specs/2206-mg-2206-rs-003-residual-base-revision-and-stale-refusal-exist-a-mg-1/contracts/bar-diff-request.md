# Contract: one-bar diff request (MG-2206)

Header `include/midigenesis/ai/bar_diff_request.h`, namespace `mg::ai`, part of mg_core.

- `std::vector<int> changedBars(const Composition& base, const Composition& edited, const std::vector<StableId>& privateTracks)`:
  1-based bars whose shared notes or controller events differ, ascending, unique.
- `Result<BarDiffRequest> buildBarDiffRequest(const BarDiffInput& in)`: errors `ai.bar_diff.no_base`,
  `ai.bar_diff.no_change`, `ai.bar_diff.not_one_bar`, `ai.bar_diff.private_only`, `ai.bar_diff.stale`, and the
  `context.*` errors of MG-488 passed through.
- `Status checkBarDiffBase(const BarDiffRequest& r, std::string_view headRevision)`: `ai.bar_diff.stale` when they differ.
- `Result<StructuredResponse> sendBarDiff(ModelProvider& p, const BarDiffRequest& r, std::string_view headRevision)`:
  checks first; on a stale base returns the error and never calls `p.send`.

Payload text (compact JSON, keys sorted by the core Json writer):
`{"base_revision":"rev_...","changed_bar_before":[tracks...],"context":{MG-488 context of the window},"kind":"mg.bar_diff/1",
"window":{"after_available":true,"before_available":true,"changed":6,"first":5,"last":7}}`

The user turn is `<instruction>\n\nBAR DIFF\n<payload text>\n`. No tools, no output schema, no grammar are attached by
this builder; callers that add tools add only product constants.
