# MG-2969 planted fault

- Fault: in src/cli/main.cpp cmdGenerate the line that turns `pc.conflicts` into `conflict: ...` lines was replaced by `(void)pc.conflicts;` (no conflict line printed, no promptConflicts stored).
- Build: `midigenesis` (agent-ninja-release), rc 0.
- Result: `ctest -R "^cli\.mg2969_"`: 0 of 2 passed.
  - cli.mg2969_prompt_key_conflicts: "two keys: conflict lines are ''", "--key override: the override line and the prompt conflict are not both printed", "unusual tempo: conflict lines are ''", "several tempi: conflict lines are ''".
  - cli.mg2969_prompt_project_metadata: "promptConflicts '<absent>' differs from the printed ''".
- The source was restored from a copy; `git diff src/cli/main.cpp` was empty afterwards and the binary was rebuilt before the final runs.
