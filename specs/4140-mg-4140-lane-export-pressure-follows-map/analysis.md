# Analysis: MG-4140 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Underspecification | HIGH | tasks T007, T008, T010 | `lanes export` does not open .mgl (src/cli/lanes_cli.cpp:290-294: .mgproj, .txt, score files, else MIDI) | T007 saves the session's score as song.mgproj (`saveProject`, as mcp_melody_harmonize_check.cpp:86-87) and runs the command on it; T010 makes the base project with the base binary's `mgl compile` and exports that |
| A2 | Observation | LOW | lane_export.cpp:402-414 | a drum part split over several lanes carries all its controls, including pressure of keys that sound in another lane, into each split lane | out of scope (no map involved); reported to the lead as a possible follow-up, not changed here |
| A3 | Coverage | LOW | SC-003 | existing lane tests already compare tracks without a map (lane_note_maps_check.cpp, last lines) | kept in the regex |

Coverage: FR-001 T003-T005; FR-002 T005; FR-003 T005, T008, T010; FR-004 T007; FR-005 T005, T007; SC-001 T005, T007; SC-002 T005; SC-003 T008, T011. 5 FR + 3 SC, 11 tasks, 100%.
Constitution: no conflict. Ambiguities 0 after A1, duplications 0, critical 0.
