# Contract: usage state files in the share folder

| File | Written by this program | Read by this program |
|------|-------------------------|----------------------|
| `midigenesis-claude-usage-state-v4-<k16>.json` | yes, under the write lock, only when readable or missing | yes, every look |
| `<state file>.stop` | when the state file cannot take a folder stop (MG-4108 FR-019); removed by the clearing command | yes, every look |
| `<state file>.extra-usage` | when the state file cannot take extra usage (FR-010); a person may remove it | yes, every look; counts 24 h from its time, or while it is there when its time cannot be read |
| `midigenesis-claude-usage-shared-v3.json` | never | only while the login has no own file (takeover or refusal) |
| `midigenesis-claude-usage-shared.json` (/2) | never | never |
| `midigenesis-claude-usage-starts.jsonl` | one line per start, takeover and stop clear, with `"login": k16` | no |

- The turn lock `midigenesis-claude-usage.lock` and the write lock `midigenesis-claude-usage-shared.lock` are shared by all
  logins.
- New code: `cli.usage.state_unreadable` (no read started, nothing sent).
- The clearing command (`midigenesis_ws factory usage --clear-suspected`) changes only the login's own file and removes its `.stop` file; it changes nothing when the login's own file cannot be read.
