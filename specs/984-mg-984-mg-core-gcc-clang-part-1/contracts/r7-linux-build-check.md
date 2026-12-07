# Contract: r7_linux_build_check (core.r7_linux_build_part1, MG-985 core.r7_linux_build_part2)

`mg_core_tests r7_linux_build_check <part1|part2> <repo root> [<fixture dir>]`
- prints `self-test <case>: caught <rule>` per planted case, `FINDING <file>:<line> [<rule>] <detail>` per finding,
  `PIN <fixture> <kind> <sha256> ok|MISMATCH (pin <sha256>)` per pin (part1);
- exit 0 and last line `r7_linux_build_check: OK (<part>: <n> files, 0 findings[, 4 pins])` when all pass; exit 1
  otherwise; exit 2 on usage error or a missing directory.
