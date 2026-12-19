# Research: MG-3757

- Decision: session-memory songs over the real song workspace service on a memory store. Rationale: the scope demands
  the service's validated atomic commit and MG-185 forbids disk writes and paths from MCP sessions. Alternative: a
  launch-configured songs directory (rejected: adds a writable path root, a new security surface, out of this id).
- Decision: assistant commits land on a `writing` draft branch as agent_patch. Rationale: the service forbids agents on
  main and non-agent_patch kinds; using them keeps every rule intact. Alternative: acting as the person (rejected: MCP is
  never the person).
- Decision: restriction marks role scope. Rationale: role tasks are run in sessions the embedding app restricts
  (MG-196); no new capability needed.
