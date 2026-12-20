# Quickstart: MG-1485

From the slot root, after building `mg_core_tests` (agent-ninja-release):

```text
ctest --preset agent-ninja-release -R "^core\.(relative_register_|metrics_identity_w1)"
```

Expected: `research_metrics_check: OK (relative_known)`, `research_metrics_check: OK (relative_metamorphic)` with the
case count (>= 35 byte-equal, 1 clipped case reported not invariant), `metrics_identity_w1_check: OK`.

Catalogue view: `midigenesis analyze <file.mid> --all` lists both ids with explanations.
