# Quickstart: MG-1029 validation

Prerequisites: MG-1028 done on the branch; MG-1009 implementation merged by the lead; slot configured with
`cmake --preset windows-msvc-ninja` through the build token (re-run after every CMake file change).

1. Before: build (agent-ninja-release, build token, below-normal, -j 8); copy product executables to
   `C:\GIT\MidiGenesis-tmp\mg-1028-1030-split\before\`; `cmake -DMODE=write -DDIR=<before> -DOUT=<before>.manifest -P
   cmake/repro_manifest.cmake`; save `ninja -t commands`, the mg_core member list and the MG-1009 baseline record.
2. Checks: `ctest --preset agent-ninja-release -R "governance\.r8_(module_edges|source_paths)" -j 4 --timeout 900`
   -> 4 pass.
3. After steps 3-6: copy to `...\after\`, write its manifest, `MODE=compare` -> `EQUAL <n> files`; normalised command
   diff empty; member lists equal; baseline song hashes equal.
4. After step 7: adherence tests and evidence entries pass; dep-graph include graph shows no new cycle.
5. Targeted tests (test token): `-R "^(governance|docs)\."` plus the core, cli, mcp and evidence suites touching
   analysis and ai (`-R "^(core|cli|mcp|evidence|research)\."`), `-j 4 --timeout 900`; only the four known failures.
6. Timing: evidence/timing-pending.md until a quiet window after Sat Dec 12 23:59 EST.
