# Contract: effort refusal (MG-3926)

| Effort | --help read | --effort listed | Level listed | Result (factory host, ask view, panel) |
|---|---|---|---|---|
| empty | any | any | any | route as before: an empty effort is never refused for the effort; a needed isolation flag that cannot be confirmed still refuses with cli.flags_missing (MG-4116) |
| E | no | - | - | factory.cli_effort_unavailable, "--help could not be read" |
| E | yes | no | - | factory.cli_effort_unavailable, "--help does not list --effort" |
| E | yes | yes | no | factory.cli_effort_unavailable, "--help does not list that level" |
| E | yes | yes | yes | route as before (MG-3915 passes `--effort E`) |

Every refusal ends with "; nothing was sent", writes no attempt and sends nothing.
