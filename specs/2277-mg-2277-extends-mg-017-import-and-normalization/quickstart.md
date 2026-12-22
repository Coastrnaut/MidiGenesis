# Quickstart: MG-2277

Build `mg_core_tests` through the build token, then run
`ctest --preset agent-ninja-release -R "backlog\.r8_004|import_preview|midi\.(import|smf)" --timeout 900`.
Expect `mg2277_notation_correction ac01: OK`. Planted control: re-anchor by bar number instead of tick in
src/analysis/notation_correction.cpp; ac01 must fail.
