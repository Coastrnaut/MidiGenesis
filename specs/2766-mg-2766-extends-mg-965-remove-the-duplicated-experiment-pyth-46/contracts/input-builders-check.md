# Contract: tests/governance/r8/input_builders.cmake

`cmake -DREPO=<root> -DWORK=<dir> [-DSCRIPTS=<folder>] -P input_builders.cmake`
Real run: `DEFECT <eNN> <rule>: <detail>` lines (none expected). Planted runs: `PLANTED <name>: rejected (<rule>)` or
`PLANTED <name>: NOT rejected (expected <rule>)`. Last line `input builders: OK (5 builders, <n> scripts ordered,
7 planted rejected)`; otherwise `input builders: FAILED ...` with FATAL_ERROR. Planted: `long` (e02 + 60 lines),
`no-cpp` (e06 without its C++ path), `no-steps`, `no-analyze`, `import-stats` (e29 + `import stats`), `order-swap`
(e06 says MG-932, e17 says MG-931), `order-low` (e01 says MG-929).
