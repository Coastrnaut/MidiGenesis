# Contract: options of studio commands

Each parameter of `studio <command> --help --json` is an option: `_` becomes `-`. Positional words are not options.

| Parameter type | Option |
|---|---|
| text | `--name TEXT` |
| whole number, number | `--name 3` |
| yes/no | `--name`, or `--name true`, `--name false` |
| list | `--name A --name B` for texts, or one JSON list `--name "[1,2]"` |
| object | `--name '{...}'` |

Refusals, exit 2, `studio.usage.params`, nothing has run:

```text
unknown option --brnch for studio snapshot (did you mean --branch?)
option --branch does not go with --request; put it in the request
unknown option --token= for studio info; write --name VALUE, not --name=VALUE
option --branch and branch in --params have different values; give it only once
```
