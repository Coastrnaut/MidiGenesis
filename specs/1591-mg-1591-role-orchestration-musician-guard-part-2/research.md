# Research: MG-1591

- Decision: "skipped" = `TaskState::Cancelled` (FR-006). Rationale: the lifecycle already has the musician's stop; adding
  a state would change the lifecycle schema. Alternative: a new Skipped state (rejected: schema change).
- Decision: reason text "waits for <key> (<state>)", joined by "; ", and "<key> was skipped but is required" for a
  cancelled required prerequisite. Rationale: names each missing prerequisite in plain words.
