# Contract: `mgl patch` and `mgl fill` over an existing plan

PATH is as typed. Standard error.

| Case | Exit | Text |
|---|---|---|
| in place, text changed | 0 | `note: --out-project replaced the project PATH; its earlier content is in PATH.bak` (as before) and `note: --out-plan replaced the plan PATH; its earlier content is in PATH.bak` |
| in place, plan text unchanged | 0 | only the project's note |
| the copy is a file the command reads | 2 | `error: the backup of --out-plan is the plan: PATH.bak; nothing was written` (also `the project`, `the patch file`) |
| the project is the copy, and the plan exists | 2 | `error: --out-project and the backup of --out-plan are the same file: PATH.bak; nothing was written` |
| ... and the plan doesn't exist yet | 2 | `the project can't be saved as 'PATH.bak': saving the plan uses that file; nothing was written` |
| the older copy can't be read | 3 | `error: cannot write 'PATH': the backup 'PATH.bak' can't be read, so it couldn't be put back; both files are as before` |
| the older copy can't be replaced | 3 | `error: cannot write 'PATH.bak': REASON; both files are as before` |
| the save failed, the plan couldn't be put back | 3 | `...; 'PATH' is new and couldn't be put back (the earlier plan is in 'PATH.bak'), 'PROJECT' is as before; the next 'mgl patch' or 'mgl fill' with these two files finishes the save` |
| the save failed, the older copy couldn't be put back | 3 | `...; the backup 'PATH.bak' was changed and couldn't be put back; both files are as before` |

Gone: `no copy of its earlier content is kept`.
