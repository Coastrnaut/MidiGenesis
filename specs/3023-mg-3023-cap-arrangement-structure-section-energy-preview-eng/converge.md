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
