# Research: MG-2922

- **Decision**: reuse the MG-2826 requested/optional rule (session roles or the default session, plus the review step;
  optional = runnable but not listed) and coordinatorRoles() as run order. **Rationale**: one definition of "requested", the
  same as the work record. **Alternatives**: a new role list (rejected: two definitions would drift).
- **Decision**: damaged = outcome with fallback true; the first in run order is recovered. **Rationale**: MG-1141 already marks
  every fallback; one part at a time keeps recovery small. **Alternatives**: recover all damaged parts (rejected by AC: "one
  damaged part"; the count shows the rest).
- **Decision**: a separate file, not an edit of role_run_report.* (passed MG-2826). **Rationale**: no change to a gated
  feature's sources; disjoint from other slots.
