# Round 8 amendment 001: no manual DAW steps; narrow docs Python

Date: 2026-12-10. Lead record, on the coordinator's brief. `round8-master-plan.md` is never edited. This file restates
two parts of it, and the pending-ledger notes of the affected ids name this file. Where it differs from the master plan,
this file governs, and above it CLAUDE.md and the owner's words.

## 1. No manual DAW steps (owner rule)

Source: the owner's rule of 2026-12-09, no manual Ableton or DAW steps: DAW work is automated with REAPER scripts.
Then the owner's decisions, recorded in the backlog (49a4e4fcc): REAPER 7.86 with Lua (ReaScript).
Wherever the master plan says "Manual/human task where applicable" for a host step, read it as follows. A REAPER 7.86
Lua script, started by the owner CMake launcher, imports, plays or renders, edits, exports and reimports, and native C++
checks compare the result. No person performs a DAW action. If the installed host cannot script a step, the run
records `unavailable` with the host version and the missing action. It never falls back to a manual step and never
reports a pass. The scripts never download anything.

| Master-plan text | Restated acceptance (automated) | Ids |
|---|---|---|
| R8F22-AC01 Whole song (line 830) | A Lua script imports the named SMF 1 with tempo changes into a new scratch project, renders or plays it headless, exports Project MIDI and reimports it. The native comparator checks the required events and timing within the stated host policy. Negative: an unverified host is reported `unavailable`, not run. Evidence: the script log, host version, file hashes and comparator report. | MG-1088 |
| R8F22-AC02 Aligned tracks (line 831) | The script imports the aligned track files. The native placement check confirms one origin and the clip intervals, and states the workaround explicitly. Negative: a planted shifted track is detected. Evidence: the tick map from the script's export. | MG-1089 |
| R8F22-AC03 Tempo/meter (line 832) | The script imports an odd-meter file with a tempo change by the documented import method. The script records the actual map behaviour with the host version. Negative: an unsupported marker is reported explicitly. | MG-1088 |
| R8F22-AC04 Edit (line 833) | The script makes one intentional note edit (`MIDI_SetNote`), exports and reimports. The native delta compare finds only the expected edit or normalisation. Negative: an unexplained loss blocks support. Evidence: the before and after reports and the roundtrip delta. | MG-1090 |
| MG-1091 scope "Ableton manual checklist" | No Ableton manual checklist is a Round 8 step. Ableton support is claimed only where an automated run exists. Otherwise it is listed `unavailable` (R8F22-AC06: only tested support claimed). | MG-1091 |
| POP-05 Deliver (line 171) "actual host export/edit/reimport" | The host export, edit and reimport are the automated REAPER Lua steps of AC01-AC04. | MG-1097 |
| POP-06 Listen/decide (line 172) "arrange/export, assign instruments in REAPER and edit one note" | The REAPER actions (arrange and export, instrument assignment, the one-note edit) are scripted the same way. The owner's listening and decision stay the owner's own: they are a judgement, not a DAW step, and they are never simulated or fabricated (no simulated listener). | MG-1097 |
| F41 planning line "Ableton manual import/edit/export/reimport on Windows if the owner runs it" | Withdrawn. The host steps are automated, or recorded `unavailable`. | MG-1097 |

## 2. Documentation tooling: narrow docs Python (CLAUDE.md governs)

The master plan's decision row A (line 37) says "No Sphinx/MyST/Sphinx-Needs or renderer project". CLAUDE.md at
547e7db7f, owner amendment of 2026-12-09 (steer.md 11.10 Q2, "A Narrow Python (Rec.)", then "Align to 11.10
(Recommended)"), allows Sphinx, MyST and Sphinx-Needs. They may run only in one locked docs environment, with a separate
docs CI job and one local docs command, under that amendment's limits: no product build, no CTest, no provider calls,
no ledger writes, and docs are never a CMake target or a gate step. It applies from the owner's Wave 0 activation.
CLAUDE.md governs, so row A's "No Sphinx" clause is superseded by that amendment. The rest of row A stands: plain
Markdown topic files, at most 39 in total.
