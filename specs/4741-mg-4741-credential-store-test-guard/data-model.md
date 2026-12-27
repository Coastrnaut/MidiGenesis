# Data model: MG-4741

No stored data changes.

| Item | Values | Rule |
|---|---|---|
| Guard | on, off | on only when `MG_NO_LIVE_CALLS` is exactly `1`, read at each call |
| Target | text | test target when it starts with `MidiGenesis/test/` and is longer than that |

| Guard | Target | Read | Write | Delete |
|---|---|---|---|---|
| off | any | system call | shape check, system call | system call |
| on | test | system call | shape check, system call | system call |
| on | other | nothing stored | shape check, then `cred.live_refused` | `cred.live_refused` |
