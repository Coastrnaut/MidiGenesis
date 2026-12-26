# MG-1204: the 8 split checks in a full Windows CI run

windows-ci run 51726190600, commit 462811aa3e (main), 2026-12-25, the run succeeded; tests at -j 4 in 8 jobs. Read from the job logs.

| Test | Job | Result | Time (s) | Cases |
|---|---|---|---|---|
| cli.r6_studio_client_cli_parity | test (3) | Passed | 25.66 | not in the log |
| cli.studio_client_cli_parity.shard2 | test (6) | Passed | 38.20 | not in the log |
| cli.studio_client_cli_parity.shard3 | test (4) | Passed | 81.63 | not in the log |
| cli.studio_client_cli_parity.shard4 | test (3) | Passed | 23.93 | not in the log |
| cli.r6_operator_authored_replay | test (4) | Passed | 36.35 | not in the log |
| cli.operator_authored_replay.shard2 | test (1) | Passed | 27.39 | not in the log |
| cli.operator_authored_replay.shard3 | test (7) | Passed | 34.86 | not in the log |
| cli.operator_authored_replay.shard4 | test (5) | Passed | 32.57 | not in the log |

Not shown:
- **Case counts.** CI prints the output of a failed test only. A check that skips itself also counts as passed, so "Passed" alone is not
  the proof amendment 001 asks for. The counts may be in the uploaded test logs of the run (artifacts ctest-logs-shard-1, -3, -4, -5, -6
  and -7, kept until 2027-03-25). They were not opened.
- **The final client.** scripts/experiments/studio.py or the checks changed after 462811aa3e (for example 9dc45338a2 and d1f015083b).
