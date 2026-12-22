# Quickstart: MG-3079

Build `mg_repo_check`, `mg_core_tests` and `midigenesis_mcp` (Release, agent-ninja preset), then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.r_idea_23204\.ac01|governance\.offline_probe_(selftest|negative))$"
```

Expected: `mcp listeners: NONE (4 cases)`; the self-test prints its OK line including the `listener-rule/*` cases.
Planted fault: make `isViolation` ignore `denyListeners`; ac01 must fail at the `planted` case.
