# Quickstart: MG-4161

```powershell
ctest --preset agent-ninja-release -R "^core\.mg4161\." -j 8
```
Expected: `core.mg4161.branch_diff` prints `mg4161_branch_diff_check: OK`. Touched-area tests: `^core\.r6_studio_branch$`,
`^core\.workspace_(version_diff|selective_merge)`. Planted faults: tasks.md.
