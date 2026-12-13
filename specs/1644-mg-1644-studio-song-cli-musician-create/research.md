# Research: Back up, archive and restore a song from the command line

## R1 Opening the song

- Decision: `backup` and the archive export open the song for writing, with its lock, like the other commands that need a settled database.
- Rationale: the copy is made by the database engine, which needs a writable connection; the lock keeps the Studio from saving in between.
- Consequence: a song that is open elsewhere is refused with the name of that program.

## R2 Exit codes

- Decision: the command maps the shared error names: an existing target 7, damaged content 5, files and folders 3, wrong words 2.
- Rationale: the shared table gives 3 to these names today, and other commands are tested against it.

## R3 One restore command for both sources

- Decision: a folder is a backup, a file is an archive; the target is always `--into`.
- Alternatives considered: `import FILE.mgarchive`. Rejected: `import` makes a new first version from notes, a restore brings the history.
