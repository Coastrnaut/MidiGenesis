# Quickstart: MG-531

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "accessible_arrangement|timeline_view|agent_overlay|keyboard_action_map|focus_traversal|accessible_naming"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.accessible_arrangement
```

Expected: each pointer action's keyboard equivalent reaches the same end state; status and listing texts name exactly the stored AI work. Owner (optional): Narrator walkthrough of the timeline (MG-540), recorded separately.
