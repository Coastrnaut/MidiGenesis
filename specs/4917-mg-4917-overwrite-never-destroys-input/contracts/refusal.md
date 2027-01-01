# Contract: refusals of MG-4917

| Case | Exit | Code |
|---|---|---|
| an output is a file that the command reads, with or without `--overwrite` | 2 | `studio.usage.output_is_input` |
| an output exists and is no input, no `--overwrite` | 7 | `studio.output.exists` (as before) |
| `listen unblind`, `range variants`: other content under a fixed name, no `--overwrite` (for `listen unblind` also with it: `--overwrite` is refused there, `listen.usage`, exit 2; MG-5012) | 7 | `studio.output.exists` |
| `audibility plan`: a file that is no job file under a job file's name, also in a dry run | 7 | `studio.output.exists` |
| `listen unblind`: one of the two files cannot be written | 3 | `listen.io`; both files as before |

`audibility plan` with an earlier plan that differs: exit 0 and one warning for each file, `studio.audibility.kept: the earlier plan.json was kept as plan-earlier-1.json`.

After each refusal every file has the bytes it had, and no new file exists.
