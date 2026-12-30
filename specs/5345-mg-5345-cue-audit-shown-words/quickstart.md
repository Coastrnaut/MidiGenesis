# Quickstart: MG-5345

Build `mg_core_tests` and `mg_studio_tests` (Release), then, with the offscreen platform:

```text
ctest --preset agent-ninja-release -R "noncolor_cues|agent_overlay|approval_inbox|accessible_arrangement|accessibility_gate"
```

Expected: all pass. At the commit "MG-5345 test" core.noncolor_cues, core.agent_overlay, the overlay panel's test and
gui.approval_inbox.replacement_preview are red: the list says "stale: staged" and has no approvals.status. See
[contracts/shown-words.md](contracts/shown-words.md).
