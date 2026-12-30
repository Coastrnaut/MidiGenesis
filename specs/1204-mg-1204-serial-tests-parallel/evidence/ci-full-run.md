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

## A later run, with case counts

windows-ci run 52648030020, commit a14ae37733 (main), 2026-12-30. All 8 checks passed; the run itself failed on three other tests
(test_mg5313_plans, research.r6_e34, cli.group5_midi_export_e2e). Read from the job logs.

| Test | Job | Time (s) | Count |
|---|---|---|---|
| cli.r6_studio_client_cli_parity | test (2) | 55.92 | 93 cases, 92 identical, 1 named as differing by itself |
| cli.studio_client_cli_parity.shard2 | test (8) | 44.09 | 93 cases, 93 identical |
| cli.studio_client_cli_parity.shard3 | test (1) | 37.33 | 93 cases, 93 identical |
| cli.studio_client_cli_parity.shard4 | test (2) | 22.24 | 92 cases, 92 identical |
| cli.r6_operator_authored_replay | test (7) | 36.29 | 24 songs, 24 calls replayed, 0 problems |
| cli.operator_authored_replay.shard2 | test (3) | 35.55 | 24 songs, 24 calls replayed, 0 problems |
| cli.operator_authored_replay.shard3 | test (4) | 33.33 | 24 songs, 24 calls replayed, 0 problems |
| cli.operator_authored_replay.shard4 | test (5) | 31.66 | 24 songs, 24 calls replayed, 0 problems |

The condition of amendment 001 is still not met: scripts/experiments/studio.py changed after a14ae37733 (seen on b40115a3d4). The next
full run on main with that client can meet it.
