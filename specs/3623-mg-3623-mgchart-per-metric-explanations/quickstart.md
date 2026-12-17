# Quickstart: per-metric explanations (MG-3623)

Prerequisite: a Release build (agent preset `agent-ninja-release`, output `build/windows-msvc-ninja/Release`).

1. Run the feature test:
   `ctest --preset agent-ninja-release -R "^cli\.term_explanation$"` → passes and prints `term_explanation_test: OK`.
2. See the product fields:
   `midigenesis midi-export tests/fixtures/chart/funk-002.mgchart --out r.mid --dialect funk --credit "Pair A"`, then
   `midigenesis suggest tests/fixtures/chart/funk-002.mgchart --reference-midi r.mid --dialect funk --lead CLAV --weights funk --json`
   → the report has `midi.melody`, `midi.unknown` (reasons start `unknown: `), `midi.explanations` and `chart.unknown`.
3. Explain a comparison in the experiment Python: `review_evidence.term_explanations(parent_report, child_report)` and
   print `review_summary.explanation_lines(...)`; identical reports give a tie on both sides and no refusals.
