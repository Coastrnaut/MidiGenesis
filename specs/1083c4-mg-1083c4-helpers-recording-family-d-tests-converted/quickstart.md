# Quickstart: MG-1083c4

1. Build through the build token (agent-ninja-release), reconfigure first after a CMake edit.
2. `ctest --preset agent-ninja-release -R "^research\.r7_(recording_step|helpers)$" -j 4 --timeout 900` through the
   test token: expect 2/2, recording step with its unchanged pass line.
3. Mutation proof (before the old file is reduced): `cmake -DROOT=<repo> -DBIN=<Release> -DPYTHON=<python>
   -DWORK=<scratch> -DLOG=<log> -P evidence/mutation-run.cmake`: every line `agree=yes`.
4. Census: `^governance\.(r8_python_census|r6_no_python_tooling|r6_test_honesty)` pass.

## Run record

- 2026-12-10, slot-5, `/speckit-implement` confirm pass: 17/17 tasks ticked with evidence; checklists conversion.md 23/23
  and requirements.md 16/16; research.r7_recording_step runs `mg_core_tests r7_recording_harness` (parts a and d in C++,
  parts b and c through `test_recording_step.py --run`, 122 lines); mutation-log.txt 8 trees and mutation-log-partd.txt
  2 paired mutants, 0 disagreements; targeted run 537/539 (evidence/targeted.txt: the known
  governance.r6_evidence_build_record and the research.r7_runner_slim flake, which passes alone).
