# Quickstart: MG-4802

Build `mg_studio_tests` and `mg_core_tests`, then (offscreen):

```text
ctest --preset agent-ninja-release -R "^backlog\.mg_4802\."
```

| Test | Shows |
|---|---|
| `kept_before_the_check` | the first answer is on disk when the repair request arrives |
| `late_cancel_keeps_the_plan` | the song is unchanged, the notice's button opens the plan, the song is made from it, 1 send |
| `killed_studio_names_the_plan` | a child process runs a real Compose and dies after the answer came, before its song is in place; the next window names the plan, 0 sends |
| `failed_compose_keeps_the_plan` | a job that fails after the answer |
| `lock_in_the_classic_window` | a refused song: the plan opens from the menu |
| `unwritable_folder_sends_nothing` | 0 sends, the reason in the status line |
| `denied_answer_not_on_disk` | held in the window, no file |
| `success_is_quiet` | no notice, the file is marked as used |
| `write_fails_later` | the folder breaks after the start: 1 send, the text in the window and the right words, in both layouts |
| `closing_asks_about_the_answer` | closing asks; "Go back" keeps window and answer; a saved answer isn't asked about |
| `earlier_answer_stays_named` | a later stored plan doesn't hide an earlier text that is only in the window |
| `compatible_elsewhere_sends_nothing` | a compatible model that isn't on this computer: refused, 0 sends |
| `unreadable_file_is_listed` | Windows: a file that another program holds is listed with the reason |

Planted faults (patches applied by hand in the work copy, never committed; logs named in tasks.md):

| Plant | Red |
|---|---|
| *no store*: the hook is not passed on (today's behaviour) | `kept_before_the_check`, `late_cancel_keeps_the_plan`, `killed_studio_names_the_plan`, `lock_in_the_classic_window`, `write_fails_later`, `closing_asks_about_the_answer`, `earlier_answer_stays_named` |
| *job does not keep*: the window's collector drops the answer | `failed_compose_keeps_the_plan` (its job is the test's own, because no plan that passes the check is known to fail afterwards) |
| *no probe* | `unwritable_folder_sends_nothing` |
| *denied written* | `denied_answer_not_on_disk` |
| *never used* (no rename) | `success_is_quiet` |
| *closing does not ask* | `closing_asks_about_the_answer` |
