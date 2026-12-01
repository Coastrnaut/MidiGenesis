# Quickstart: MG-381 Branch creation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "branch_creation|test_workspace_versions|workspace_|governance\.edit_paths"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R branch_creation
```

Expected: `workspace_branch_creation_check: OK` - for every source kind the captured world (heads, histories, undo
states, names, stored content count and size) is identical before and after creation, the alternative starts with the
source content and empty undo stacks, editing it never touches the source, and every refusal stores nothing.
`test_workspace_versions` branchFromRetainedRevision passes on a SQLite file. Contract:
[contracts/branch-creation.md](contracts/branch-creation.md).
