# Quickstart: MG-4802

Build `mg_studio_tests` and `mg_core_tests`, then (offscreen):

```text
ctest --preset agent-ninja-release -R "^backlog\.mg_4802\."
```

| Test | Shows |
|---|---|
| `kept_before_the_check` | the first answer is on disk when the repair request arrives |
| `late_cancel_keeps_the_plan` | the song is unchanged, the notice's button opens the plan, the song is made from it, 1 send |
| `killed_studio_names_the_plan` | a child process dies during the second request; the next window names the plan, 0 sends |
| `failed_compose_keeps_the_plan` | a job that fails after the answer |
| `lock_in_the_classic_window` | a refused song: the plan opens from the menu |
| `unwritable_folder_sends_nothing` | 0 sends, the reason in the status line |
| `denied_answer_not_on_disk` | held in the window, no file |
| `success_is_quiet` | no notice, the file is marked as used |

Planted faults (patches applied by hand in the work copy, never committed; logs named in tasks.md): *no store* (the hook is not passed on: today's behaviour) turns the first five red; *no probe* turns the sixth red; *denied written* turns the seventh red; *never used* (no rename) turns the eighth red.
