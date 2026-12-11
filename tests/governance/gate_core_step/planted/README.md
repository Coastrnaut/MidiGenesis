# MG-1201 planted cases (CTest governance.gate_core_step_dropped_list_selftest)

Each folder holds `list.tsv` (a dropped list) and `inventory.txt` (the build's inventory: the Release suite for
`release`, the core preset's tests for `core`). `expect` is `OK` or a text the failure output must contain.

| case | mode | expect |
|---|---|---|
| good-release | release | OK |
| good-core | core | OK |
| filter-match | release | matches the gate's core filter |
| duplicate | release | is listed twice |
| unsorted | release | is out of order |
| wrong-header | release | the header is |
| wrong-reason | release | reason 'same test' |
| wrong-yes | release | in_release_suite 'no' |
| absent-release | release | cli.z is not in this build's Release suite |
| missing-dropped | core | cli.c is dropped by the core filter but missing from the list |
| extra-listed | core | cli.z is listed but this core build does not drop it |
