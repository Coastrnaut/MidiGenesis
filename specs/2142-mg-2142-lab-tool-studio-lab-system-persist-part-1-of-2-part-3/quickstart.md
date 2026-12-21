# Quickstart

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "cap_0514\.ac03|catalog\.(semantic_diversity|integration)"` passes. The committed
   report tests/resources/generated/catalog/semantic-diversity.md comes from `catalog_tool diversity-report <repo root>`.

## Fail-check

Release build, 2026-12-21. With the review distance back at the failing threshold, 0.20, the test
`backlog.cap_0514.ac03_close_pairs_listed_for_review` failed: "wrong: pairs below 0.40, closest first, equal distances by id".
With 0.40 restored it passes.
