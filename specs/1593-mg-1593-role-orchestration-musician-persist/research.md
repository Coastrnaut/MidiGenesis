# Research: MG-1593

- Decision: the arm line is a coordinator run-log note (role "coordinator", stage "plan") added at start, so it shows in
  the run log the person reads. Alternative: only a status line (rejected: lost after the next status).
- Decision: tools off = no tool policy on the coordinator (existing path: no tool definitions, one provider call per
  role). Rationale: reuses the reference behaviour named in MG-1588 AC-1.
- Decision: missing `tool_turns` in an older resume record reads as 4 (the default).
