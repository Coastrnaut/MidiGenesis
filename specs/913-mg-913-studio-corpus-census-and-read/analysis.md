# Analysis (MG-913), 2026-12-07

No CRITICAL or HIGH findings. Coverage: FR-001..017 all mapped; SC-006 partial.
- C1 MEDIUM: SC-006 timing not measured by a task -> record the census time in T018 (equivalence.md).
- C2 MEDIUM: FR-016 needs an explicit assertion -> T007 asserts the record key set holds no text field.
- F1 LOW: `studio.refused.corpus.holdout_path` must map to exit 7 -> checked in T005.
