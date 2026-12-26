# Converge record: MG-3023 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report. Outcome: PART. The Qt-free view and its text are
built and tested; there is no user PATH in this feature by its own clarification (the studio panel is the GUI split).
Placement: a new header include/midigenesis/arrange/energy_preview.h beside energy_curve.h (tasks named energy_curve.h/.cpp),
so the MG-441 curve files stay unchanged. SC-003 reading: 100 ms is the preview's own work from the curve the panel
already holds (`sectionEnergyPreview(song, curve)`); the MG-441 curve alone takes about 280 ms on the 200-bar, 16-track
song and is timed apart in the check's output.

Entry point chain (no binary entry point): `sectionEnergyPreview` src/arrange/energy_preview.cpp:48 -> the curve overload
-> `analysis::partTrajectories` (MG-1467) -> `sectionEnergyPreviewText` :120 (after the overload).

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 per section: label, bars, target, measured, in, out, motions | energy_preview.cpp | backlog.mg_3023.ac01_preview_layers_controllers (tier_gate) | met |
| FR-002 the MG-1467 part rule | partTrajectories sounding flags | same | met |
| FR-003 controller motions (>= 2 values, first/last/lowest/highest, up/down/both, names, program changes apart) | energy_preview.cpp | same | met |
| FR-004 read-only, opt-in, curve text unchanged | the check compares the curve text and song JSON | same | met |
| FR-005 no metric or CHART change | no registry code touched | (by reading) | met |
| SC-002 planted run rejected | `planted` mode | backlog.mg_3023.ac01_planted (tier_gate) | met |
| SC-003 under 100 ms | see the reading above | backlog.mg_3023.ac01_preview_layers_controllers | met as read above |

```
PATH   none: the spec's clarification defers the display to the studio panel (GUI split); no CLI or MCP surface
INPUT  the planted four-section song built in the check
SEES   (text) "chorus (bar 9, 4 bars): target 0.80, measured ..." and "  motion: Pad 1 volume up 70 -> 110 (70..110)"
STORED nothing
KILL   not applicable
NOT    a held controller is not a motion; no sections gives "no declared sections"
TEST   backlog.mg_3023.ac01_preview_layers_controllers (gate tier), through mg_core_tests, not a product binary
```
Planted fault: planted-mg3023-controller-motions-dropped.patch.

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, FR-002, FR-003, SC-001 | src/arrange/energy_preview.cpp | backlog.mg_3023.ac01_preview_layers_controllers (t1.log:167) |
| FR-004, FR-005 | read-only; curve and metric values unchanged | core.energy_curve (t1.log:171), backlog.cap_0125.ac01_inspect_energy_section (t1.log:175), cli.analyze_all_metrics (t1.log:148), core.metrics_identity_w1 (t1.log:210), cli.r6_studio_analyze_seeds (t1.log:211) |
| SC-002 | energy_preview_check.cpp planted | backlog.mg_3023.ac01_planted (t1.log:169) |
| SC-003 | preview with its curve, serial, outside the gate | backlog.mg_3023.sc003_timing (t1.log:213) |

No command, action or tool reaches the preview: MG-4729 is the route to a person. Until then this is a library view and its tests, and no person can see it.
