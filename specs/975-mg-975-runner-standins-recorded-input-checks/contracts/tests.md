# Contract: the four CTests

| Test | Command | Labels | Timeout | Pass |
|---|---|---|---|---|
| evidence.r7_runner_failure_standins | `mg_core_tests r6_runner_harness failure_standins --repo --python --git --midigenesis --studio-core --standin` | evidence | 600 | `r7_runner_failure_standins: OK` |
| governance.r7_recorded_inputs_no_peek | `mg_core_tests r7_recorded_inputs_no_peek --repo --git --work --evidence` | governance | 600 | `r7_recorded_inputs_no_peek: OK` |
| governance.r7_fixture_regeneration | `cmake -DROOT -DBIN -DWORK -P tests/r6/runner/fixture_regeneration.cmake` | governance | 600 | `r7_fixture_regeneration: OK` |
| governance.r7_residual_python | `cmake -DROOT -DWORK -P tests/r6/runner/residual_python.cmake` | governance | 300 | `r7_residual_python: OK` |

Failure output: one `FAIL <id>: <message>` line per failed check and a non-zero exit. Refusal codes checked: exit 7
`entry.refused.recorded.missing` and `entry.refused.recorded.other_run`.
