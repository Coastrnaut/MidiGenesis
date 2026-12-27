# MG-3918 converge (2026-12-22, slot 5, reading only)

Read spec.md, plan.md, tasks.md and tests/core_standalone/controller_roundtrip_check.cpp (registered
backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu and backlog.cap_0501.ac04_keep_imported_cc_curve_export, both
passing in run t4). No product file changed (FR-006: the tests found no gap). Constitution: test-only, Qt-free, offline.

| Item | Met by | Result |
|---|---|---|
| FR-001 V3 write and read keep every controller event (tick, type, number, value, order) | controller_roundtrip_check.cpp swell(): sameControls(t.controls, got->controls) over CC 11 swell, CC 64 x4, pitch bend x2 | met |
| FR-002 note order and each note's start, pitch, length, velocity | sameNotes (sorted by start, pitch) in swell and curve | met |
| FR-003 imported curve exported without edits unchanged, two points at one tick kept | curve(): 768 points + second point at 3000; import vs source, export vs import | met |
| FR-004 after a one-span edit every point outside unchanged | curve(): drawEdit/applyExpressionEdit bars 2-3, outside vs outsideBack, inside vs redrawn | met |
| FR-005 two planted faults fail the comparison | order-swapped (swell), resampled-curve (curve) | met |
| FR-006 product code only where a test finds a gap | none needed; src/midi/smf.cpp unchanged by MG-3918 | met |
| SC-001 100% controls and notes after a round trip | swell() | met |
| SC-002 dense curve >= 100 points, two at one tick, 100% equal | curve() size check and comparison | met |
| SC-003 100% outside the span equal | curve() | met |
| SC-004 each planted fault fails | swell() / curve() planted checks | met |
| US1/AC1 swell of >= 8 points and sustain twice | 10 CC 11 points; CC 64 press/release twice | met |
| US1/AC2 release and press at one tick | cc(1920,64,0), cc(1920,64,127) and order-swapped check | met |
| US1/AC3 chord and a note at a controller's tick | three-note chords at every bar start, CC 11 at 0 and 1920 | met |
| US2/AC1 | as FR-003 | met |
| US2/AC2 | as FR-004 | met |
| Edge: curve point at tick 0 | curve() starts at tick 0 | met |
| Edge: controller before note-on in the file at one tick | read-back order is equal; the byte order is not checked directly | met by behaviour (LOW) |
| Edge: V1/V2 change nothing for these cases | only V3 is exercised (Clarification: V3 is the default) | LOW, not tested |

Outcome: converged; no FR, SC or acceptance gap; two LOW edge notes. tasks.md unchanged.
