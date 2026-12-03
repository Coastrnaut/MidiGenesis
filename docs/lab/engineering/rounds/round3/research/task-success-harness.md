# Research notes: MG-552 Task success harness

Sources: S930 (Sauro, task times), S931 (Nielsen and Budiu, success rate); S430, S431 (keystroke-level model) and S432
(QTest) reused. Paraphrased; design inputs only. The harness is scripted automation of the UI; its numbers are not a
usability result.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S930 Sauro 2011 | Task time can be reported for successful attempts, as time to failure or as total time; prefer median or geometric mean for small samples; times are most useful relatively | Scripted journey times are comparable only between builds measured by the same harness on the same host; report median and range with host load | Arithmetic mean; single run | `usability.task_success_checker`, `usability.task_success_record` |
| S931 Nielsen and Budiu 2001/2021 | Success is binary per attempt, reported as a share; partial success as separate levels, never averaged; coarse metric | Binary run outcome from an oracle over the saved workspace; completion rate and step error rate per journey; expected refusals and gaps apart | Averaged partial credit | checker recomputes rates; fixtures |
| S430, S431 KLM | Physical operators: keystrokes (Shift counted), pointing, button presses | Count clicks, key chords, keystrokes, typed characters and dialogs separately | Clicks only | stable counts across runs |
| S432 QTest | Synthetic mouse and key events delivered to widgets | Real controls receive the same events a person's input produces, offscreen | UI Automation on a visible desktop | smoke run |

## Limits

- Synthetic input skips the operating system's input queue and needs no visual search, reading or decision time; times
  are far shorter than a person's and must not be read as human task times.
- The script knows where every control is; discoverability and learnability are not measured (MG-314 records
  discoverability flags for the classic studio).
- Preconditions (an existing song, a plan for comparison) are prepared untimed by direct calls.
- Timing is measured on a shared development host where other checkouts may build; the load sample before the timed
  runs is recorded with the report.
