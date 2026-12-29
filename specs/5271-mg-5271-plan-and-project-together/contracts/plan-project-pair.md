# Contract: saving plan and project (adds to MG-161's cli.md and MG-3758's mgl-fill.md)

- `checkPairNames(plan, project)`: `pair.same_file` when the plan would be the project, its `.bak` or the note. Asked before anything is read.
- `PairLock`: a command that changes a song takes it for the project before it reads and keeps it until it has saved. Never two
  at once: for another project the first is let go.
- `savePlanAndProject(files, options)`: saves both. Before that it finishes an unfinished save of the same project and tells
  `options.say`, also when its own save then fails. On a failure the message ends with what the two files hold now:
  "both files are as before", "both files are new" or "'<plan>' is new and '<project>' is as before", or says that nothing was
  changed or written. Codes: `pair.same_file`, `pair.busy`, and those of the writer.
- `finishUnfinishedSave(plan, project, options)`: for commands that write. Finishes the save if it belongs to these two files. An
  error means that the two may not belong together: the command ends with exit 3 before it does anything else.
- `unfinishedSave(plan, project)`: for commands that only read. The new project, if a save of these two files was stopped between
  them; writes nothing. An error as above.
- `PairOptions::reached(step)`: for tests; called after the note, after the plan and after the project were written.

Commands: exit 0, 2 (the plan's name), 3 (a file error) and the rest as before. The answer on the output channel is unchanged. On the
error channel, as `note: [<code>] ...`:

| Code | Said by | Meaning |
|---|---|---|
| `mgl.pair.finished` | patch, fill | an earlier save is finished now |
| `mgl.pair.kept` | patch, fill | a file was changed since; the project of that save is kept under the name given |
| `mgl.pair.unfinished` | revision, dry runs | this is about the finished state |
| `mgl.pair.changed` | revision, dry runs | a file was changed since; nothing is written |
| `mgl.pair.damaged` | all | the note is damaged and isn't used; the next `mgl patch` or `mgl fill` that saves the project replaces it (a save in the studio doesn't) |
