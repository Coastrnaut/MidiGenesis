# Quickstart: MG-2448

Build `mg_core_tests` (agent Ninja preset, through the build token), then:

```
ctest --preset agent-ninja-release -R "^backlog\.r8_175\." --timeout 900
```

Expected: ac01 and ac02 pass; ac01_planted (state-only landing) and ac02_planted (head as Original) pass only because
the same assertions fail on the planted variant. MG-339's `core.workspace_receipt_standalone` still passes.
