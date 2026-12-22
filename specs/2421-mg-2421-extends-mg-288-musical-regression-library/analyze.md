# Specification Analysis Report: MG-2421

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | SC-003, T003 | Byte identity "before and after the change" cannot be compared inside one build | Accepted: T003 proves no `mg:declare` event is written without marks or declarations; the existing MIDI goldens and round-trip tests (T007 regex) guard the bytes |
| C1 | Coverage | LOW | Edge Cases (foreign file) | File from another program without marks | Covered by the unchanged `core.midi_round_trip_examples` in T007 |

**Coverage**: FR-001 T002,T003,T005; FR-002 T003,T005,T006; FR-003 T003,T005; FR-004 T003,T007; FR-005 T003,T004,T007;
SC-001..SC-004 T003,T007. Coverage 100%.

Constitution: mg_core only (Qt-free), offline, opt-in output so historical hashes hold, original library cases only. No conflict.
Metrics: 5 FR, 4 SC, 8 tasks, ambiguity 0, duplication 0, critical 0. Next: implement.
