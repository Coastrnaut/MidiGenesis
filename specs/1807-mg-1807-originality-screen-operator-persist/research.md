# Research: MG-1807

## R1 Home
- Decision: a command of `mg_evidence`, the Qt-free evidence tool that already holds the sealed-path refusals.
- Alternatives: a robocopy/rsync wrapper (rejected: /MIR and --delete styles are exactly what the AC forbids, and they need path scripting); a studio command (rejected: the studio is the product, the backup is an operator tool).

## R2 Not entering sealed folders
- Decision: walk with `directory_iterator` per folder and decide on the folder's name before iterating it.
- Rationale: `recursive_directory_iterator` would list a folder's children before the skip could be applied in some orders; the manual walk never opens an excluded folder.

## R3 Overwrite safety
- Decision: copy to `<target>.mgbackup.tmp`, then put it into place with a hard link, or a copy without overwrite where links are not supported; both fail when the target exists (a rename would replace a file created after the check); existing targets are compared by sha256.
- Rationale: no partial files; a race cannot replace a destination file.

## R4 Size check
- Decision: size from the directory entry before reading; limit 94,371,840 bytes (90 MiB), lowerable by `--max-mb`.
