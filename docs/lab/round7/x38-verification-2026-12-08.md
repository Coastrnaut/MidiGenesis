# X38 regenerated corpus: research verification, 2026-12-08

Scope: the regenerated MG-286 and MG-375 sources of deviations.md items 23 and 25, as copied to the private results
repository (`x38/MG-286/regen-*`, `x38/MG-375/regen-*`). Read-only: no run, no spend, nothing outside `x38/`. This
note covers integrity and provenance only. It writes no metric, estimate or outcome.

## Integrity

Every run folder's `MANIFEST.sha256` was checked with `sha256sum -c`. In every folder the number of entries equals the
number of files, with 0 failures.

| Source | Run | Files | Seeds | .mid | Build |
|---|---|---|---|---|---|
| MG-286 local-llm | 20261208T011022Z | 175 | 2026, 7, 99 | 33 | 6d4cc7969 |
| MG-286 local-llm-tools | 20261208T054836Z | 99 | 2026, 7, 99 | 14 | 6d4cc7969 |
| MG-286 claude-direct-mgl | 20261208T183354Z | 246 | 2026, 7 | 53 | 17c4a82bd |
| MG-286 claude-tools | 20261208T230710Z | 116 | 7 | 25 | 17c4a82bd |
| MG-375 qwen plan_only | 20261208T083609Z | 12 | - | - | 6d4cc7969 |
| MG-375 qwen tool_use | 20261208T125655Z | 12 | - | - | 6d4cc7969 |
| MG-375 claude effort low, plan_only | 20261208T191433Z | 11 | - | - | 17c4a82bd |
| MG-375 claude effort low, tool_use | 20261208T200150Z | 11 | - | - | 17c4a82bd |
| MG-375 claude effort medium, plan_only | 20261208T203912Z | 11 | - | - | 17c4a82bd |
| MG-375 claude effort medium, tool_use | 20261208T213349Z | 11 | - | - | 17c4a82bd |

Every MG-375 run exited 0. The MG-286 claude-tools arm has seed 7 only; seed 2026 of that arm is not regenerated, as
item 25 states. Every run-meta note says "a new sample on this build, not the record", as item 23 requires.

## Two builds

- The local arms ran on 6d4cc7969 and the Claude arms on 17c4a82bd.
- `git diff --stat 6d4cc7969 17c4a82bd -- src` touches only three files:
  - src/analysis/experiment_stats_multiverse.cpp and src/analysis/level_summary.cpp, which are statistics;
  - src/theory/fixtures_v1.cpp, which only gains a new function, `detectV1`.
- No generation, MIDI, CLI, provider or harness source differs between the two builds. So the split does not change
  how the songs were made.
- The paper still names both builds next to any cross-arm reading, because item 23 says results are reported per
  build.

## Open

- At the time of the check, the MG-286 claude-tools and the MG-375 claude effort-medium tool_use folders were not yet
  committed in the results repository (`git status`: untracked).
- The X38 total charged so far against the 415 USD cumulative cap (item 25) comes from engineering's key-ring ledger.
  Research did not total it from per-call fields. The four MG-375 Claude runs report 47.02 USD between them
  (wire `charged_usd_this_run`: 8.448836, 6.712548, 9.1065, 22.752692).
- The X8 re-measurement on this corpus, labelled as a new sample, is the next research step. MG-944 T013 and MG-947
  T019 (engineering) compare against it.

## Update, 2026-12-08 evening

- Both folders listed above as untracked were committed in the results repository by b69d22f (18:27 EST), with
  tracked files equal to the files on disk.
- Charged spend, summed per run from each run's own wire.jsonl (MG-286) and the MG-375 `charged_usd_this_run`
  fields:

  | Source | Arm | USD |
  |---|---|---|
  | MG-375 | low plan_only | 8.448836 |
  | MG-375 | low tool_use | 6.712548 |
  | MG-375 | medium plan_only | 9.106500 |
  | MG-375 | medium tool_use | 22.752692 |
  | MG-286 | claude-direct-mgl seed 2026 | 3.559292 |
  | MG-286 | claude-direct-mgl seed 7 | 2.887132 |
  | MG-286 | claude-tools seed 7 | 3.811604 |
  | | X38 reruns total | 57.278604 |
  | | with item 25's partial MG-375 run (1.451910) | 58.730514 |

- The cap is 415 USD cumulative. The key ring shows 59.097536 USD spent in total, which fits these sums.
- Research's Evidence 500 share: about 401.27 USD remains for the supplement once RP-031 (40) is set aside.
