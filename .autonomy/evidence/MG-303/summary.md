# MG-303 evidence summary (agent worktree, base 4c19f4cd0b8c332560a70e6ce06abe9cdf2eb9da, uncommitted feature changes)

Host: Windows 11, MSVC, Qt 6.11.1 msvc2022_64, Python 3.12. Analyst walkthrough of the MG-302 inventory; no participants, no timings.

| Step | Command | Exit | Log | SHA-256 |
|---|---|---|---|---|
| red phase (checker and document absent) | `python -I tests/scripts/test_task_analysis_check.py; python -I scripts/task_analysis_check.py` | 5 / 2 | red-phase.log | 89f440f59f323437b940b1243fdf337d6c176b318401899e034b9753f7a24fcc |
| configure | `cmake --preset windows-msvc` | 0 | configure.log | 321284f2ab0b104236cac1ae1c7cab546d9f74ae4e07a8a2f4bfb4c189f7da76 |
| release build (/W4 /WX) | `cmake --build --preset windows-msvc-release -j 16` | 0 | build-release.log | 7aed81e557dc5c46afe47f8fa2094153f798fb6b8e9bcf87f5e6929bac6ab167 |
| targeted release tests (21/21) | `ctest --preset windows-msvc-release -j 16 -R <ux., governance.research, studio.startup, docs., policy.>` | 0 | ctest-targeted.log | 77f738d002040442e92d26429d85fc9ff555c51d3dfcefc23077f6258dcca0d1 |
| core configure | `cmake --preset windows-msvc-core` | 0 | core-configure.log | 06fb96d774a4f766c917a1fb269d9f0d6aa88c52f4837d3b7f151087b556afe2 |
| core tests (2/2) | `ctest --preset windows-msvc-core-debug -j 16 -R ux.task_analysis` | 0 | core-ctest.log | b632b540a43322bd9eeeace4808c54f6a6a15b42658d15e3f623dcd1ea1c414e |

Checker result: 6 journeys, 64 steps, 23 failure points, all references resolve. Negative test: 13/13 (12 defect classes + committed document passes).
Debug build/tests not run (lead speed rule 2026-11-30). Owner walkthrough not performed.
