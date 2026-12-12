# Contract: MG-1034

## tests/cmake/MidiGenesisParamTests.cmake
`mg_param_tests(FAMILY <f> NAME <pattern> CASES <c...> COMMAND <args...> [PASS_REGULAR_EXPRESSION <re>] [TIMEOUT <s>]
[ENVIRONMENT <e...>])`; `@CASE@` replaced in NAME, COMMAND, pass pattern and ENVIRONMENT. Registers
`governance.r8_test_temp_reset` once (FIXTURES_SETUP mg_test_temp, LABELS governance).

## tests/governance/r8/test_families.cmake
```text
cmake -DCTEST=<ctest> -DBUILD_DIR=<dir> [-DCONFIG=<cfg>] -DLIST=<test-families.tsv> -P test_families.cmake
cmake -DMODE=reset -DDIR=<build>/test-temp -P test_families.cmake
cmake -DSELF_TEST=ON -DWORK=<dir> -P test_families.cmake
```
- check fails: `test families: MISSING <family> <test>` (listed, not registered), `test families: COUNT <family>
  declared <d> registered <r>`, `test families: NO_TEMP <test>`, `test families: OUTSIDE <test> <dir>`,
  `test families: SHARED <dir> <test1> <test2>`; pass `test families: OK <f> families, <c> cases`.
- reset: refuses a DIR whose last component is not `test-temp`; prints `test temp reset: removed <n> entries`.
- self-test: missing case, extra declared case, shared TEMP, outside TEMP (each must fail), clean list (pass), crash
  containment (R4); prints `test families self-test: OK (6 cases)`.
