# Research: MG-1974

- **Decision**: Detail per harmony statement. **Rationale**: in an MGL plan the bulky per-section content is the harmony
  (chord bars); tracks are shared and short. One harmony per request keeps every reply small. **Alternative**: one
  request per section returning whole section blocks (sections reference shared names, so splitting by section would
  duplicate shared harmonies).
- **Decision**: A separate planning call, not a change to SongSessionPlanner. **Rationale**: the durable planner's
  one-shot path, digests and records stay byte-for-byte; wiring is later work. **Alternative**: a planner mode (touches
  the durable state machine and its recorded requests).
- **Decision**: Stop at the first failure with a named reason. **Rationale**: the no-automatic-resend rule.
