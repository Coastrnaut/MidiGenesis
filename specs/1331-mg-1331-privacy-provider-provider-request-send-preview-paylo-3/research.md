# Research: MG-1331

- **Decision**: fix `pin_held` with `modelReported` instead of adding a status field. **Rationale**: the record already
  carries the certification (MG-657) and the missing-id marker (MG-3798); the bug is that one ignores the other.
  **Alternatives**: a session-level pin status (new field, new replay rule, no extra information).
- **Decision**: failed calls keep today's `pin_held`. **Rationale**: AC-1 is about replies; changing failure records
  would change many existing expectations for no gain. **Alternatives**: `pin_held` false on every failure.
- **Decision (lead ruling suggested)**: split MG-1329's single served-model code into mismatch and not-reported, folded
  into MG-1329 T004 if it is still unbuilt. **Rationale**: one place for the stop; the AC asks to tell the two apart.
- **Decision**: the bypass sensitivity proof opens plain TCP connections from the test. **Rationale**: the released host
  cannot be mutated by a test; showing that the forms reach the stand-in when no rule is applied proves the refusals come
  from the rule. **Alternatives**: a planted build flag in the product (a test seam in shipped code, rejected).
- Risk: name resolution of `localhost.`, `127.1` and `2130706433` differs by platform; at least one must reach the
  stand-in on each CI platform, else the list is extended.
- Risk: a mock that replies ok with no model under a pin now records `pin_held` false; search tests for such mocks first.
