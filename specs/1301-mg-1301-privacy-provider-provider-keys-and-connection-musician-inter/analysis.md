# Analysis: MG-1301 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| C1 | Coverage | MEDIUM | spec FR-004, plan Splits | FR-004 (ring sends go through the ring's caps and rollover, no switch during a connection) needs the route wiring in src/gui/ai_connection.cpp, which is a GUI split; no task of this feature can prove it. | FR-004 now states that this feature supplies the resolved source and credential, and that the send wrapping is delivered by the route-wiring split; T024 hands it over. |
| C2 | Underspecification | MEDIUM | spec FR-003 "announced once per connection" | Showing the announcement is studio-window work; the resolver can only return it. | FR-003 split into "returns the announcement" (here) and "shown once per connection" (split). |
| I1 | Inconsistency | MEDIUM | T011, T014 | Linux read-only listing and the saved-key port were only described for Windows; macOS and Linux behaviour of `hasSavedKey` was unstated. | T014 names Windows (Credential Manager), macOS (Keychain) and Linux (no port: present false). |
| I2 | Inconsistency | LOW | T011 | Existing tests expect `studio.host.no_key_store` only from the Qt-free host (keys_cli_check.cpp:407, :612); the Linux ws-host change must not alter them. | T011 notes that those expectations stay unchanged. |
| U1 | Underspecification | LOW | spec Edge Cases | "The active key loses its secret between resolution and send" has no task. | Recorded as covered by the existing MG-871 credential-missing refusal; no new task (regression `cli.r6_studio_keys`). |

Coverage: FR-001/002 → T004-T006; FR-003/005 → T002-T003, T007-T009; FR-004 → split (C1); FR-006 → T010-T013;
FR-007 → T014-T017; FR-008 → T008; FR-009 → T018-T020; FR-010 → T005, T008, T012, T016, T019. SC-001..SC-005 each map
to one named test. Constitution: no conflicts (offline core, no silent switch, no resend, Qt-free core, privacy).
Metrics: 10 FRs, 24 tasks, 9/10 FRs with tasks here (FR-004 by split), 0 critical, 0 duplicates.
