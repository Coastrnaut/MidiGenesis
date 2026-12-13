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
