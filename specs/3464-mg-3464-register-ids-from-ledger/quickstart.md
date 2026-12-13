# Quickstart: MG-3464

1. `cmake --build --preset agent-ninja-release --target mg_repo_check` compiles without a warning.
2. In the full test run: `governance.research_register` passes, and its output holds the unchanged line
   `research register: OK: ... 165/165 features covered`.
3. By hand: add MG-1140 to the `informs` list of a source and to the feature map; `mg_repo_check research-register` passes.
   Do the same with MG-995; it fails and names MG-995.
