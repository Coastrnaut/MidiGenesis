# Contract: A/B player text (MG-1389)

```cpp
namespace mg::orch {
// One judge line for the A/B player. `decision` null = no reading; `loadedPair` non-empty and different from
// decision->pair = a reading for another pair. Never a winner when the two orders gave different valid picks.
std::string judgeDecisionText(const PairDecision* decision, std::string_view loadedPair = {});
}
namespace mg::exporter {
// Two lines: A raw, B aligned with the count of `pair.aligned`.
std::vector<std::string> abRenderLabels(const AbPair& pair);
}
```

Panel (`mg::gui::AbAuditionPanel`):
- `setJudgeDecision(std::optional<orch::PairDecision>, QString pairId)`; `judgeText()` returns the label text.
- `abAuditionJudge` QLabel: read-only, speaks its own text (the studio rule exposeLabelText), accessible description
  "Judge reading of this pair", word wrap, reachable by Tab.
- `alignedText()` starts with the two label lines, then the existing aligned and onlyInB lines.
- Loading a different pair (another keyB) clears the decision.

Tests: `backlog.cap_0099.ac01_show_judge_order_disagreement_tie`, `..._planted`;
`backlog.cap_0099.ac02_show_raw_aligned_render_comparison`, `..._planted`; `gui.ab_audition.judge_and_render_labels`.
