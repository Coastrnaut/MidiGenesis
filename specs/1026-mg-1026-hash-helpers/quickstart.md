# Quickstart: validate MG-1026

Prerequisites: MG-1023 implemented on the branch; MG-1004 and MG-1021 have appended to tests/governance/CMakeLists.txt
(S11) or the lead allows the append.

1. Build `agent-ninja-release` through the build token (`-DMODE=try`, -j 8, below-normal).
2. `ctest --preset agent-ninja-release -R "^core\.util_(hash_|crc_fnv)" -j 4 --timeout 900` -> 4/4.
3. `ctest ... -R "^governance\.r8_oracle_contamination$"` -> OK line, 0 defects, plantings reported.
4. Zero-change regression: `ctest ... -R "pianoroll|pairwise|motif|workspace|archive|corpus|repo_check|ux_|shot"
   -j 4 --timeout 900` -> same results as before.
5. `ctest ... -R "^(governance|docs)\."` -> only the four known round8/integ failures.
