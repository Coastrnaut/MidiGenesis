# MG-1201 planted cases (CTest governance.gate_core_step_dropped_list_selftest)

Each folder holds `list.tsv` (a dropped list) and `inventory.txt` (the build's inventory: the Release suite for
`release`, the core preset's tests for `core`). `expect` is `OK` or a text the failure output must contain. A case with its own `gate.cmake` uses that
filter definition instead of the repository's. A case with its own `windows_only.tsv` passes it as the Windows-only
registry (a listed name with present 0 that the inventory lacks is skipped, and so is one with present 1 listed as `<name> (Disabled)`). Every inventory holds the two explicit keeps (cli.version,
cli.reproduce) except keep-missing.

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
| keep-listed | release | kept test cli.version is in the dropped list |
| keep-missing | core | kept test cli.reproduce is not in this build's core inventory |
| keep-not-in-filter | core | kept test cli.version does not match the gate's core filter |
| windows-only-absent | release | OK |
| windows-only-disabled | release | OK |
| disabled-not-windows-only | release | cli.w is not in this build's Release suite |
