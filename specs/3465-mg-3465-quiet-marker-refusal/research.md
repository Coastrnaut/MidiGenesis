# Research: MG-3465

- Decision: refuse at once, no waiting. Rationale: the gate never waits (lock policy); the lead re-runs gates on a schedule. Alternative: wait like build_token's wait mode (would hold a gate slot silently).
- Decision: run and prepare only. Rationale: AC-3, a started workflow's step goes on. Alternative: also step (would stop a started gate).
- Decision: no change to build_token.cmake. Rationale: it already refuses every pool with path, first line and age (cases 31-34). Alternative: a shared helper file (more change, no gain).
