# Data model

## The value at the start

| `MG_NO_LIVE_CALLS` | Program outside the runners | Runner, paid path named | Runner, anything else |
|---|---|---|---|
| absent, empty | `1`, silent | `1`, silent | `1`, silent |
| `1` | kept, silent | kept, silent | kept, silent |
| `0` | `1`, one line | kept, one line | `1`, one line |
| other | `1`, one line | `1`, one line | `1`, one line |

"Paid path named": `mg_qt_tests provider_smoke ... --key-file FILE ...`. `mg_real_run` has no guard and keeps every value.

## Program list

`<build>/test-programs/<config>.txt`, one line per program: `kind|name|file|left-out`

| Field | Values |
|---|---|
| kind | `test` (defined under `tests/`), `paid` (`mg_real_run`), `product` (defined under `src/`, `tools/` or `plugins/`), `unknown` (anything else) |
| name | the program's build name |
| file | full path of the built program |
| left-out | `1` when the default build leaves it out, else `0` |
