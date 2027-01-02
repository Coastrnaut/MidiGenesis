# Tasks: The formatter has its own proof beside the grammar fuzzer (MG-2952)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was done before this list; each task names its commit. Boxes are
open for the independent reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A formatter fault is found although the fuzzer is content (P1)

- [ ] T001 [US1] Formatter properties over songs, examples and 5,000 generated plans in `tests/r6/mgl/roundtrip/properties_check.cpp` (e534b81066, bfca494859). Test `core.r6_mgl_roundtrip_properties`.
- [ ] T002 [US1] Planted formatter fault, found and shrunk, in `tests/r6/mgl/roundtrip/shrink_check.cpp` (e534b81066). Test `core.r6_mgl_roundtrip_shrink`.

## User Story 2 - Broken text is refused for the right reason (P2)

- [ ] T003 [US2] Ten kinds of damage, each with its code and place, in `tests/r6/mgl/fuzz/grammar_fuzz_check.cpp` (69b18b9750, ffd0d7b582). Tests `core.r6_mgl_grammar_fuzz`, `core.r6_mgl_grammar_fuzz_planted`, `core.r6_mgl_grammar_fuzz_coverage`.

## Dependencies

None; the two stories are independent.
