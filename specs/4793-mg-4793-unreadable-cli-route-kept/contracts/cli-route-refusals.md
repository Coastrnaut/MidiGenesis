# Contract: refusals of the Claude Code route

| Action | File unreadable | File just repaired |
|---|---|---|
| turn on or off | `cli.settings.unreadable`, off | done on the stored settings |
| apply settings | `cli.settings.unreadable` | `cli.settings.read_again`, stored values shown |
| give or withdraw consent | `cli.settings.unreadable` | done on the stored settings |
| prepare a send | `cli.settings.unreadable` | done on the stored settings |
| send | `cli.settings.unreadable`, 0 programs started | done on the stored settings, cap and count (`cli.calls.cap` when used up; `cli.preview_mismatch` when the model is another one) |
| song batch in the studio | `cli.settings.unreadable`, nothing planned | done on the stored settings |

The message holds the full path, the reason and the ways out (spec.md, Owner texts T1 to T3). The file's bytes never change through
any action in the middle column. A file that was renamed
is new settings: Claude Code is off until the person turns it on. Codes that exist today keep their meaning: `cli.settings.write` still means that a file could not
be saved.
