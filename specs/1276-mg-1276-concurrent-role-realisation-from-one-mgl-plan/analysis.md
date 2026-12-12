# Specification Analysis Report: MG-1276

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| O1 | Ordering | LOW | tasks T009 after T004-T008 | Offline guards are scheduled after the run code | Implement the guards in the same edit as T004 (they precede any send by construction); T009 remains the place they are ticked |
| U1 | Underspecification | LOW | spec FR-003 | "accepts a role result limited to that track" | Enforced by the job's ingestion scope (tracks = that track), so a reply touching another track is quarantined (MG-362) |
| U2 | Underspecification | LOW | data-model request text | The section/chord summary in the request is not fixed | Request text = "mg.realise/1 arm=<arm> tracks=<names> bars=<n> chords=<symbols by bar>"; mocks match on the tracks field only |

**Coverage Summary**

| Requirement | Has Task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 | yes | T004 | base = compiled plan, notes cleared |
| FR-002 | yes | T009, T010 | three refusals, 0 sends |
| FR-003 | yes | T005 | |
| FR-004 | yes | T006 | |
| FR-005 | yes | T007, T008 | scores, outcome, merge check, calls |
| FR-006 | yes | T009, T010 | dry plan |
| FR-007 | yes | T007, T008 | JSON, digest |
| SC-001 | yes | T008 | |
| SC-002 | yes | T008 | planted clash |
| SC-003 | yes | T010 | |
| SC-004 | yes | T008 | |

Constitution alignment: no issues (offline guard refuses non-mock providers; Qt-free).
Unmapped tasks: T001-T003, T011 (setup/polish).
Metrics: 11 requirements, 11 tasks, coverage 100%, ambiguities 1 (LOW), duplications 0, critical 0.

Next actions: proceed to /speckit-implement.
