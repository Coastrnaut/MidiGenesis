# Contract: output files

`outputClash(outputs, inputs)` returns an empty text, or the reason to refuse:

- an output is an input: `<output> names <input>: <path>; nothing was written`
- two outputs are one file: `<output 1> and <output 2> name the same file: <path>; nothing was written`

Files with an empty path are skipped. An output marked as keeping a backup, when it exists, also counts with the name of its backup:
`the backup of <output>`. It writes nothing.

`existingFiles(paths)` returns the paths that exist, in the given order.

`writeFilesTogether(files)`:

- Two files that are one: `io.same_file`, nothing written.
- Every file is prepared in full beside its target first. A failure there changes no target.
- The targets are then replaced in the given order. When one cannot be replaced, those already replaced are put back and files that
  did not exist before are removed. The error keeps the code of the failed step.
- The error text ends with `; no file was changed`, or with `; new: ...; as before: ...` and, for each new file that had earlier
  content, `; the earlier content of X is kept in Y`.
- A file with `keepBackup` that exists gets its `.bak` as one more member of the set, before the file itself.
- `io.folder_flush` (in place, not confirmed by the disk) does not undo the set; it is returned after every file is in place.
- One file is prepared and replaced in the same way.

`midigenesis export FILE --out OUT.mid --ports N`: exit 2 for a clash; exit 3 when the set cannot be written; `replaced: NAME (it
existed before this export)` on standard error for each port file that existed.
