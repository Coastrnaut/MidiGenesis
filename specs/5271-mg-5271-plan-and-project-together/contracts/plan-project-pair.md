# Contract: saving plan and project (adds to MG-161's cli.md and MG-3758's mgl-fill.md)

- `savePlanAndProject(files, options)`: saves both. Before that it finishes an unfinished save of the same project. Its value is
  what is to be said about that, or empty. On a failure the message ends with what the two files hold now:
  "both files are as before", "both files are new" or "'<plan>' is new and '<project>' is as before".
  Codes: `pair.same_file`, `pair.busy`, and those of the writer.
- `finishUnfinishedSave(plan, project)`: for commands that write. Finishes the save if it belongs to these two files. Value as above.
  A failure leaves the note, and the command ends with exit 3 before it does anything else.
- `unfinishedSave(plan, project)`: for commands that only read. The new project, if a save of these two files was stopped between
  them; writes nothing.
- `PairOptions::reached(step)`: for tests; called after the note, after the plan and after the project were written.

Commands: exit 0, 2 (same file), 3 (a file error) and the rest as before. What is said goes to the error channel as
`note: [mgl.pair.finished] ...`, `note: [mgl.pair.unfinished] ...` (reading commands) or `note: [mgl.pair.dropped] ...`.
The answer on the output channel is unchanged.
