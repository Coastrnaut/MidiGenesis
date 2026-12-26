# Converge: MG-2116 (velocity arc per section)
Date: 2026-12-24. Commit: 9cae07d6ba on feat/group-16-midi-export (group 16, part B). Outcome: converged.
Logs: C:/GIT/MidiGenesis-tmp/group-logs/g16/t2.log, t5.log, final.log; planted run
C:/GIT/MidiGenesis-tmp/spec-handover/red-g16-plants.log with planted-2116-arc-low-mid-section.patch.

| Item | Caller from a product entry point | Registered gate test (ctest name) | Result |
|---|---|---|---|
| FR-001 | `midigenesis generate --velocity-arc phrase|section` (main.cpp requestFrom; bad value exit 2, cli.bad_velocity_arc) | cli.g16_generate_export_e2e | Passed |
| FR-002 | song.cpp fills HumanizeOptions::sectionSpans; rhythm_arrangement.cpp humanize | backlog.cap_0500a.ac01_velocity_arc_section_start; backlog.cap_0500a.ac02_velocity_arc_song | Passed; ac01 red under the plant |
| FR-003 | generate without the option or with phrase | cli.g16_generate_export_e2e (sha256 equals the baseline of drop fc642405e1, recorded in spec.md) | Passed |
| FR-004 | package.cpp request JSON, written only for "section" | backlog.cap_0500a.ac03_velocity_arc_stored; cli.g16_generate_export_e2e (project holds it only with the option) | Passed |
| FR-005 | generate help and the printed note "velocity arc: per section" | cli.g16_generate_export_e2e | Passed |
| FR-006 | no metric code changed (diff touches no src/analysis file) | review of the diff | Met |
| SC-001..SC-003 | as above | as above | Passed |

Stored work: cli.g16_generate_export_e2e kills a real 2048-bar generate (about 3 s) that writes over an earlier song and
project; each file is then either the one of before, byte for byte, or a whole new file the program reads back.
Finding for the owner of generate: the MIDI file is written before the project, so a stop between the two can leave a new
MIDI beside the old project (both whole). No golden song changed: the default route is byte-identical.
