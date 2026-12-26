# Texts

BASE is today's reason, for example "the output file X was not written: ...". The code and the exit code are those of the failed file.

## Several files

BASE; already written: A; already replaced: B; not written: C, D

Parts with no file are left out. When none was written: "BASE; no file was written; not written: C, D".

## `studio song create`

- Stored song: "the song was made and is on draft DRAFT (version ID); FILES. Run the same command with --resume to write the files from it; no provider is asked again"
- With files already written, it ends with ", and with --overwrite for the files that are there".
- An approval in the same command: "; the approval was not recorded" before the last sentence.
- On a copy: "the song was made on a copy and was not kept; FILES".

## Refused before the start

Today's reasons and codes: `studio.output.exists` (7), `studio.output.inside_project` (7), `studio.io.output` (3).

`studio.usage.same_output` (2): "--out and --plan-out name the same file; give each its own name; nothing was changed"

## The approval could not be stored

BASE; the song was made and is on draft DRAFT (version ID) and its files were written; only the approval was not recorded. Run the same command with --resume and --overwrite to approve it; no provider is asked again

## A refused choice for a plan value

REASON; the plan stays on draft DRAFT and no song was made. On a copy or in a trial run: REASON; nothing was changed
