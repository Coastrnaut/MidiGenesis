# Analysis: MG-1393

## 2026-12-13

Checked again after the code was written.

Checklist: all ticks read against the spec and confirmed. Analysis (this file was missing and is new): 6 of 6
requirements have a task; no contradiction between spec, plan and tasks. The plan names grammar revision 2 and schema
revision 4; later features raised both again, which is no contradiction.

Code: the operation is found in the text form, the JSON form, the range check and the patch step, it is written as
status D0 or A0 and never as a controller, and `analyze` adds its block only when there is something to report. No
open gap was found. T010 stays open: the test was never run.

Converge, run once more on its own: 6 requirements, 5 scenarios and 2 edge cases against the code, no new task. Read
in addition, because the first reading did not look there: what happens to pressure after the plan is compiled. Range
check, exact clip, section edit and the live player keep both kinds. Only the sound renderer (FluidSynth) ignores
pressure, so a rendered preview sounds the same with and without it; the spec does not ask for more, but nobody has
told the musician.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own. Covered before: FR-002 and
FR-003 in mgl_pressure_check; FR-005 the counts, the MPE zone and the empty report there; FR-006 in the version corpus
(r6_mgl_versions), which compiles the older plans and compares the MIDI files with recorded hashes. Missing until
today, now added: the two ends 0 and 127 as accepted values and 128 refused for one key (FR-001), the MIDI messages
made from the JSON form (FR-001, FR-002), and that the example in the guide is the tested one (FR-004). One thing has
no test of its own: that 'analyze' prints no 'expression' entry for a song without such events; it was read in
src/cli/main.cpp, where the entry is written only for a report that is not empty. No fault in the code was found.
Written, not run.
