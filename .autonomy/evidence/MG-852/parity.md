# MG-852 (R6-276) parity: Python scripts vs mg_repo_check subcommands

Driver: `python -I .autonomy/evidence/MG-852/parity_run.py <mg_repo_check>` from the slot root; revision 2f4896cf4.
Verdict = exit code, number of `ERROR` lines, first 16 hex digits of the sha256 of the sorted `ERROR` lines;
`stdout` = the whole standard output is byte-identical. Planted reports live under out/ (not committed).

## perf-baseline (was scripts/perf_baseline_check.py)

| Case | Old exit / defects / digest | New | stdout | Verdict |
|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| baseline_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| baseline_valid.json --baseline | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| baseline_debug.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| baseline_debug.json --baseline | 1 / 1 / 561b3a6e9c0e0481 | 1 / 1 / 561b3a6e9c0e0481 | yes | equal |
| baseline_missing_journey.json | 1 / 1 / 663b4dba964d8ed0 | 1 / 1 / 663b4dba964d8ed0 | yes | equal |
| baseline_missing_journey.json --baseline | 1 / 1 / 663b4dba964d8ed0 | 1 / 1 / 663b4dba964d8ed0 | yes | equal |
| baseline_bad_stats.json | 1 / 1 / c73bb052f0017c2a | 1 / 1 / c73bb052f0017c2a | yes | equal |
| baseline_bad_stats.json --baseline | 1 / 1 / c73bb052f0017c2a | 1 / 1 / c73bb052f0017c2a | yes | equal |
| baseline_missing_metadata.json | 1 / 1 / 152df58a32eac1e0 | 1 / 1 / 152df58a32eac1e0 | yes | equal |
| baseline_missing_metadata.json --baseline | 1 / 1 / 152df58a32eac1e0 | 1 / 1 / 152df58a32eac1e0 | yes | equal |
| planted-p95-above-max | 1 / 1 / 69580b519527b202 | 1 / 1 / 69580b519527b202 | yes | equal |
| planted-debug-baseline | 1 / 1 / f556c92f990182da | 1 / 1 / f556c92f990182da | yes | equal |
| planted-personal-path | 1 / 1 / 87dd76c4f7c74f90 | 1 / 1 / 87dd76c4f7c74f90 | yes | equal |
| unreadable-missing | 2 / 1 / 5d775617b0b9f800 | 2 / 1 / 5d775617b0b9f800 | yes | equal |
| unreadable-not-json | 2 / 1 / c4d9a28b6e726beb | 2 / 1 / c4d9a28b6e726beb | yes | equal |
| no-report | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |
| both-modes | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |

## frame-budget (was scripts/frame_budget_check.py)

| Case | Old exit / defects / digest | New | stdout | Verdict |
|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| frame_budget_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| frame_budget_valid.json --record | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| frame_budget_missing_row.json | 1 / 1 / 6c40923588449e8a | 1 / 1 / 6c40923588449e8a | yes | equal |
| frame_budget_missing_row.json --record | 1 / 1 / 6c40923588449e8a | 1 / 1 / 6c40923588449e8a | yes | equal |
| frame_budget_bad_label.json | 1 / 1 / c15bac81b3db5bf3 | 1 / 1 / c15bac81b3db5bf3 | yes | equal |
| frame_budget_bad_label.json --record | 1 / 1 / c15bac81b3db5bf3 | 1 / 1 / c15bac81b3db5bf3 | yes | equal |
| frame_budget_bad_runs.json | 1 / 1 / 2249a273b740a796 | 1 / 1 / 2249a273b740a796 | yes | equal |
| frame_budget_bad_runs.json --record | 1 / 1 / 2249a273b740a796 | 1 / 1 / 2249a273b740a796 | yes | equal |
| frame_budget_no_overlay.json | 1 / 1 / 38be0f8e6216c632 | 1 / 1 / 38be0f8e6216c632 | yes | equal |
| frame_budget_no_overlay.json --record | 1 / 1 / 38be0f8e6216c632 | 1 / 1 / 38be0f8e6216c632 | yes | equal |
| planted-over-16.7-labelled-met | 1 / 1 / 0a863eb260062d0d | 1 / 1 / 0a863eb260062d0d | yes | equal |
| planted-over-33-labelled-met | 1 / 2 / 72932216dd6b5877 | 1 / 2 / 72932216dd6b5877 | yes | equal |
| unreadable-missing | 2 / 1 / 5d775617b0b9f800 | 2 / 1 / 5d775617b0b9f800 | yes | equal |
| unreadable-not-json | 2 / 1 / c4d9a28b6e726beb | 2 / 1 / c4d9a28b6e726beb | yes | equal |
| no-report | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |
| both-modes | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |

## interaction-latency (was scripts/interaction_latency_check.py)

| Case | Old exit / defects / digest | New | stdout | Verdict |
|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| record:perf.interaction_latency_record | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| interaction_latency_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| interaction_latency_valid.json --record | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| interaction_latency_missing_row.json | 1 / 1 / 32e0d777d4df732e | 1 / 1 / 32e0d777d4df732e | yes | equal |
| interaction_latency_missing_row.json --record | 1 / 1 / 32e0d777d4df732e | 1 / 1 / 32e0d777d4df732e | yes | equal |
| interaction_latency_bad_label.json | 1 / 1 / 246e7e194eb4f170 | 1 / 1 / 246e7e194eb4f170 | yes | equal |
| interaction_latency_bad_label.json --record | 1 / 1 / 246e7e194eb4f170 | 1 / 1 / 246e7e194eb4f170 | yes | equal |
| interaction_latency_label_on_core.json | 1 / 1 / 5a745d10e3085d2e | 1 / 1 / 5a745d10e3085d2e | yes | equal |
| interaction_latency_label_on_core.json --record | 1 / 1 / 5a745d10e3085d2e | 1 / 1 / 5a745d10e3085d2e | yes | equal |
| interaction_latency_unverified.json | 1 / 1 / b6d09b188aede7d6 | 1 / 1 / b6d09b188aede7d6 | yes | equal |
| interaction_latency_unverified.json --record | 1 / 1 / b6d09b188aede7d6 | 1 / 1 / b6d09b188aede7d6 | yes | equal |
| interaction_latency_v2_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| interaction_latency_v2_valid.json --record | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| interaction_latency_v2_missing_store_row.json | 1 / 1 / e8dcc348a767e86d | 1 / 1 / e8dcc348a767e86d | yes | equal |
| interaction_latency_v2_missing_store_row.json --record | 1 / 1 / e8dcc348a767e86d | 1 / 1 / e8dcc348a767e86d | yes | equal |
| interaction_latency_v2_bad_store_label.json | 1 / 1 / d3edbdb6205fec04 | 1 / 1 / d3edbdb6205fec04 | yes | equal |
| interaction_latency_v2_bad_store_label.json --record | 1 / 1 / d3edbdb6205fec04 | 1 / 1 / d3edbdb6205fec04 | yes | equal |
| interaction_latency_v2_no_store_mode.json | 1 / 1 / 9d6142d8ec8c7e90 | 1 / 1 / 9d6142d8ec8c7e90 | yes | equal |
| interaction_latency_v2_no_store_mode.json --record | 1 / 1 / 9d6142d8ec8c7e90 | 1 / 1 / 9d6142d8ec8c7e90 | yes | equal |
| planted-click-over-100-labelled-met | 1 / 1 / eb2e16869b99bc6a | 1 / 1 / eb2e16869b99bc6a | yes | equal |
| unreadable-missing | 2 / 1 / 5d775617b0b9f800 | 2 / 1 / 5d775617b0b9f800 | yes | equal |
| unreadable-not-json | 2 / 1 / c4d9a28b6e726beb | 2 / 1 / c4d9a28b6e726beb | yes | equal |
| no-report | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |
| both-modes | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |

## workspace-scale (was scripts/workspace_scale_check.py)

| Case | Old exit / defects / digest | New | stdout | Verdict |
|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| workspace_scale_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| workspace_scale_valid.json --record | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| workspace_scale_scan.json | 1 / 1 / bdd0a3794ac37e0a | 1 / 1 / bdd0a3794ac37e0a | yes | equal |
| workspace_scale_scan.json --record | 1 / 1 / bdd0a3794ac37e0a | 1 / 1 / bdd0a3794ac37e0a | yes | equal |
| workspace_scale_pruned.json | 1 / 1 / 73f8cc91838213d6 | 1 / 1 / 73f8cc91838213d6 | yes | equal |
| workspace_scale_pruned.json --record | 1 / 1 / 73f8cc91838213d6 | 1 / 1 / 73f8cc91838213d6 | yes | equal |
| workspace_scale_wal.json | 1 / 1 / 27d748ec015af309 | 1 / 1 / 27d748ec015af309 | yes | equal |
| workspace_scale_wal.json --record | 1 / 1 / 27d748ec015af309 | 1 / 1 / 27d748ec015af309 | yes | equal |
| workspace_scale_ratio.json | 1 / 1 / 294cde174b6eb811 | 1 / 1 / 294cde174b6eb811 | yes | equal |
| workspace_scale_ratio.json --record | 1 / 1 / 294cde174b6eb811 | 1 / 1 / 294cde174b6eb811 | yes | equal |
| planted-ratio-over-1.25-labelled-ok | 1 / 1 / 10cce2df4cb645ad | 1 / 1 / 10cce2df4cb645ad | yes | equal |
| planted-size-not-object | 1 / 0 / e3b0c44298fc1c14 | 1 / 0 / e3b0c44298fc1c14 | yes | equal |
| unreadable-missing | 2 / 1 / 5d775617b0b9f800 | 2 / 1 / 5d775617b0b9f800 | yes | equal |
| unreadable-not-json | 2 / 1 / c4d9a28b6e726beb | 2 / 1 / c4d9a28b6e726beb | yes | equal |
| no-report | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |
| both-modes | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |

## memory-budget (was scripts/memory_budget_check.py)

| Case | Old exit / defects / digest | New | stdout | Verdict |
|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| memory_budget_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| memory_budget_valid.json --record | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| memory_budget_cap_violated.json | 1 / 1 / ee18f55cfdc64652 | 1 / 1 / ee18f55cfdc64652 | yes | equal |
| memory_budget_cap_violated.json --record | 1 / 1 / ee18f55cfdc64652 | 1 / 1 / ee18f55cfdc64652 | yes | equal |
| memory_budget_bad_slope.json | 1 / 1 / 147a6d0369bf288b | 1 / 1 / 147a6d0369bf288b | yes | equal |
| memory_budget_bad_slope.json --record | 1 / 1 / 147a6d0369bf288b | 1 / 1 / 147a6d0369bf288b | yes | equal |
| memory_budget_missing_row.json | 1 / 1 / 2bdbea4bfea3fca8 | 1 / 1 / 2bdbea4bfea3fca8 | yes | equal |
| memory_budget_missing_row.json --record | 1 / 1 / 2bdbea4bfea3fca8 | 1 / 1 / 2bdbea4bfea3fca8 | yes | equal |
| planted-history-over-cap | 1 / 1 / 2bc14eb0628ced36 | 1 / 1 / 2bc14eb0628ced36 | yes | equal |
| planted-retained-per-version | 1 / 1 / 2e8d101c8049df3a | 1 / 1 / 2e8d101c8049df3a | yes | equal |
| unreadable-missing | 2 / 1 / 5d775617b0b9f800 | 2 / 1 / 5d775617b0b9f800 | yes | equal |
| unreadable-not-json | 2 / 1 / c4d9a28b6e726beb | 2 / 1 / c4d9a28b6e726beb | yes | equal |
| no-report | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |
| both-modes | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |

## startup-resume (was scripts/startup_resume_check.py)

| Case | Old exit / defects / digest | New | stdout | Verdict |
|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| startup_resume_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| startup_resume_valid.json --record | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| startup_resume_missing_row.json | 1 / 1 / c4d60a77d79d2622 | 1 / 1 / c4d60a77d79d2622 | yes | equal |
| startup_resume_missing_row.json --record | 1 / 1 / c4d60a77d79d2622 | 1 / 1 / c4d60a77d79d2622 | yes | equal |
| startup_resume_bad_p95.json | 1 / 3 / f4812b8800bcb3b4 | 1 / 3 / f4812b8800bcb3b4 | yes | equal |
| startup_resume_bad_p95.json --record | 1 / 3 / f4812b8800bcb3b4 | 1 / 3 / f4812b8800bcb3b4 | yes | equal |
| startup_resume_promised.json | 1 / 6 / fd3dce73846487b1 | 1 / 6 / fd3dce73846487b1 | yes | equal |
| startup_resume_promised.json --record | 1 / 6 / fd3dce73846487b1 | 1 / 6 / fd3dce73846487b1 | yes | equal |
| startup_resume_no_recovery.json | 1 / 3 / 30796ff3bafe53df | 1 / 3 / 30796ff3bafe53df | yes | equal |
| startup_resume_no_recovery.json --record | 1 / 3 / 30796ff3bafe53df | 1 / 3 / 30796ff3bafe53df | yes | equal |
| planted-speed-label | 1 / 1 / d41fbda5b604e902 | 1 / 1 / d41fbda5b604e902 | yes | equal |
| unreadable-missing | 2 / 1 / 5d775617b0b9f800 | 2 / 1 / 5d775617b0b9f800 | yes | equal |
| unreadable-not-json | 2 / 1 / c4d9a28b6e726beb | 2 / 1 / c4d9a28b6e726beb | yes | equal |
| no-report | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |
| both-modes | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |

## performance-gate (was scripts/performance_gate.py)

| Case | Old exit / defects / digest | New | stdout | Verdict |
|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| check:run-20261201T183644Z | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| check:run-20261201T173942Z | 2 / 1 / 8a36ac3aa7e8e9d1 | 2 / 1 / 8a36ac3aa7e8e9d1 | yes | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| check:performance_gate_valid.json | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | equal |
| check:performance_gate_no_host.json | 1 / 1 / 9dcd5cbe75e0e2e9 | 1 / 1 / 9dcd5cbe75e0e2e9 | yes | equal |
| check:performance_gate_missing_metric.json | 1 / 1 / 1f50502b8e32ef53 | 1 / 1 / 1f50502b8e32ef53 | yes | equal |
| check:performance_gate_false_target.json | 1 / 1 / 24a752d4091da4e5 | 1 / 1 / 24a752d4091da4e5 | yes | equal |
| check:performance_gate_hidden_regression.json | 1 / 1 / 7ff6e7af45348eea | 1 / 1 / 7ff6e7af45348eea | yes | equal |
| check-unreadable | 2 / 1 / 8a36ac3aa7e8e9d1 | 2 / 1 / 8a36ac3aa7e8e9d1 | yes | equal |
| manifest-unreadable | 2 / 1 / e7c839e65df16b59 | 2 / 1 / e7c839e65df16b59 | yes | equal |
| no-mode | 2 / 0 / e3b0c44298fc1c14 | 2 / 0 / e3b0c44298fc1c14 | yes | equal |

Gate `run` on copies of the recorded run folders (gate.json/gate.md removed first; old and new each
write into their own copy):

| Run | Args | Old exit | New exit | stdout | gate.json sha256 old = new | gate.md sha256 old = new |
|---|---|---|---|---|---|---|
| run-20261201T173942Z | - | 1 | 1 | yes | deb13b4eeb0c087d = deb13b4eeb0c087d | 9a966aaa429f71a0 = 9a966aaa429f71a0 |
| run-20261201T173942Z | --contaminated frame=planted concurrent load --contaminated studio=second | 1 | 1 | yes | f538b944c9eb36b8 = f538b944c9eb36b8 | 8e53df234be4a70c = 8e53df234be4a70c |
| run-20261201T175404Z | - | 0 | 0 | yes | c1423cc46172482c = c1423cc46172482c | 24236ca8fdc7e21f = 24236ca8fdc7e21f |
| run-20261201T175404Z | --contaminated frame=planted concurrent load --contaminated studio=second | 0 | 0 | yes | 8e02baa4343654a2 = 8e02baa4343654a2 | 15938381142ecb8b = 15938381142ecb8b |
| run-20261201T183644Z | - | 1 | 1 | yes | c01d2939eb72278e = c01d2939eb72278e | 1699d8425f84cde9 = 1699d8425f84cde9 |
| run-20261201T183644Z | --contaminated frame=planted concurrent load --contaminated studio=second | 1 | 1 | yes | c4ea8d19657899b9 = c4ea8d19657899b9 | b6177095a965b842 = b6177095a965b842 |

Total cases: 132; verdicts that differ: 0.
