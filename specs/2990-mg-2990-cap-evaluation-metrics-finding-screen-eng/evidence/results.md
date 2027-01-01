# MG-2990: results (2027-01-01, branch integ/nb-0101, Windows x64, Release)

| Run | Result | Log |
|---|---|---|
| The test before the mend: a version was named by the first eight characters of its id | `backlog.mg_2990.ac01_anchor_fix_removed` failed; recorded and removing version both read "rev_01a2" | closeout/nb-join/red2990.log |
| After the mend (801ce868f4): the last eight characters | `backlog.mg_2990.ac01_anchor_fix_removed` and `ac01_planted` passed | closeout/nb-join/own-small.log |
| Regression: `core.agent_findings`, `backlog.mg_2526.ac01_revision_link`, `ac01_planted` | passed | closeout/nb-join/own-small.log |

The logs are in MidiGenesis-tmp on the build computer. The product tests (`ctest --preset agent-ninja-product`) are the gate's part and not in this table.
