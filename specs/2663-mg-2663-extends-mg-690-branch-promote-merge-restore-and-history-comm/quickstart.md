# Quickstart: MG-2663

Build `mg_core_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^core\.(r6_studio_branch_stock_|r6_studio_branch$|semantic_merge)"
```

Expected: each `core.r6_studio_branch_stock_<mode>` prints `r6_studio_branch_stock_check: OK`.
- semantic: refused merge exit 7, state unchanged, each finding has its sentence; accepted merge writes one version.
- hashes: three heads equal the pinned hashes; the studio path on a copy gives equal facts.
- stale: merge, promote and restore with an old base exit 7, state unchanged.
- replay: `branch-verbs` run with a transcript, replay identical for every line.
