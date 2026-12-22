# Quickstart: candidate archive view (MG-3853)

Build (slot root, through the token): targets `mg_core_tests mg_studio_tests`.

```
ctest --preset agent-ninja-release -R "^(core\.candidate_archive_view|core\.candidate_archive|gui\.candidate_browser\..*)$"
```

Expected: `candidate_archive_view_check: OK`; the GUI slot keeps 4 of 7, shows 2 similar and 1 not_draft rows with their
codes, opens each member's branch (the host signal carries the branch) and writes no event.
