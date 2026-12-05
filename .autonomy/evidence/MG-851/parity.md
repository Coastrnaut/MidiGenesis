# MG-851 (R6-275) parity record

Old: the Python check (`python -I scripts/<file> --root DIR [args]`). New: `mg_repo_check <subcommand> --root DIR [args]`. Executable: `mg_repo_check.exe`. Defect lines (every output line except the pass and violation-count summary lines; `info:` and missing-input lines are compared too) are compared sorted, with planted roots scrubbed to `<root>`. Planted fixtures: `mg_repo_check <subcommand> --plant DIR` (the cases of the former self-tests and of the evaluation protocol harness); each planted case runs on its own copy per side. Extra cases: synthetic ledgers through `--ledger` (as the ledger-extend suites pass them), a missing ledger and a tree without the protocol.

## handoff (replaces scripts/handoff_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 19 | 19 | yes |
| backlog_too_short | 1 | 1 | 20 | 20 | yes |
| baseline | 0 | 0 | 19 | 19 | yes |
| checkpoint_does_not_link_the_handoff | 1 | 1 | 20 | 20 | yes |
| e-mail | 1 | 1 | 20 | 20 | yes |
| hold_not_marked | 1 | 1 | 20 | 20 | yes |
| ledger_gains_a_pending_feature | 1 | 1 | 20 | 20 | yes |
| limitation_path_missing | 1 | 1 | 20 | 20 | yes |
| limitation_topic_missing | 1 | 1 | 20 | 20 | yes |
| missing_handoff | 2 | 2 | 1 | 1 | yes |
| no_checkpoint_links_the_round_4_handoff | 1 | 1 | 20 | 20 | yes |
| open_item_dropped | 1 | 1 | 21 | 21 | yes |
| owner_action_dropped | 1 | 1 | 20 | 20 | yes |
| passed_since_is_info_only | 0 | 0 | 20 | 20 | yes |
| profile_path | 1 | 1 | 20 | 20 | yes |
| prompt_with_attribution | 1 | 1 | 20 | 20 | yes |
| prompt_without_ledger | 1 | 1 | 20 | 20 | yes |
| resume_command_missing | 1 | 1 | 20 | 20 | yes |
| round_3_handoff_does_not_link_round_4 | 1 | 1 | 20 | 20 | yes |
| round_4_ledger_gains_a_pending_feature | 1 | 1 | 20 | 20 | yes |
| round_4_open_item_dropped | 1 | 1 | 19 | 19 | yes |
| round_4_owner_check_key_dropped | 1 | 1 | 20 | 20 | yes |
| round_4_owner_sub-gate_dropped | 1 | 1 | 21 | 21 | yes |
| round_4_profile_path | 1 | 1 | 20 | 20 | yes |
| round_4_spend_ledger_not_cited | 1 | 1 | 20 | 20 | yes |
| round_4_what-changed_section_missing | 1 | 1 | 20 | 20 | yes |
| section_missing | 1 | 1 | 42 | 42 | yes |
| stale_checkpoint | 1 | 1 | 20 | 20 | yes |
| status_without_HOLD | 1 | 1 | 20 | 20 | yes |
| status_without_preview | 1 | 1 | 20 | 20 | yes |
| ledger-round3-only | 0 | 0 | 16 | 16 | yes |
| ledger-through-round4 | 0 | 0 | 18 | 18 | yes |
| ledger-round5-pending | 0 | 0 | 19 | 19 | yes |
| ledger-missing | 2 | 2 | 1 | 1 | yes |

### handoff / current-tree

```text
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / backlog_too_short

```text
ERROR H7 future backlog has 0 numbered items (at least 5)
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / baseline

```text
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / checkpoint_does_not_link_the_handoff

```text
ERROR H8 no checkpoint links docs/lab/engineering/rounds/round3/handoff.md with the resume command
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / e-mail

```text
ERROR H9 docs/lab/engineering/rounds/round3/handoff.md:13 e-mail address
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / hold_not_marked

```text
ERROR H4 MG-135 is an owner hold but its open-work row does not say 'hold'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / ledger_gains_a_pending_feature

```text
ERROR H4 MG-001 (pending) is not listed under '## Open work' (active task lost)
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / limitation_path_missing

```text
ERROR H6 limitation 'Performance targets' cites a missing path docs/lab/engineering/rounds/round3/performance/none.md
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / limitation_topic_missing

```text
ERROR H6 required limitation topic 'undocked' missing
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / missing_handoff

```text
handoff: missing input docs/lab/engineering/rounds/round3/handoff.md
```

### handoff / no_checkpoint_links_the_round_4_handoff

```text
ERROR H12 no checkpoint links docs/lab/engineering/rounds/round4/handoff.md with the resume command
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / open_item_dropped

```text
ERROR H4 MG-010 (blocked) is not listed under '## Open work' (active task lost)
ERROR H4 MG-010 is an owner hold but its open-work row does not say 'hold'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / owner_action_dropped

```text
ERROR H5 MG-351 real-validation sub-gate (pending) is not listed under '## Owner actions'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / passed_since_is_info_only

```text
info: MG-010 is listed as open work but has passed since the handoff was written
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / profile_path

```text
ERROR H9 docs/lab/engineering/rounds/round3/handoff.md:13 user-profile path
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / prompt_with_attribution

```text
ERROR H3 one-shot prompt carries attribution text
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / prompt_without_ledger

```text
ERROR H3 one-shot prompt does not name .autonomy/ledger.json
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / resume_command_missing

```text
ERROR H2 resume block lacks 'python scripts/ledger.py validate'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_3_handoff_does_not_link_round_4

```text
ERROR H12 docs/lab/engineering/rounds/round3/handoff.md does not link the Round 4 handoff (docs/lab/engineering/rounds/round4/handoff.md)
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_4_ledger_gains_a_pending_feature

```text
ERROR H10 MG-583 (pending) is not listed under Round 4 '## Open work'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_4_open_item_dropped

```text
ERROR H10 MG-610 (pending) is not listed under Round 4 '## Open work'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_4_owner_check_key_dropped

```text
ERROR H11 owner check ABLETON-IMPORT is not listed under Round 4 '## Owner actions'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_4_owner_sub-gate_dropped

```text
ERROR H11 MG-609 real-validation sub-gate (pending) is not listed under Round 4 '## Owner actions'
ERROR H11 owner check SCREENSHOT-REVIEW is not listed under Round 4 '## Owner actions'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_4_profile_path

```text
ERROR H9 docs/lab/engineering/rounds/round4/handoff.md:13 user-profile path
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_4_spend_ledger_not_cited

```text
ERROR H10 Round 4 real-run results do not cite .autonomy/evidence/real-runs-20261201/spend.md
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / round_4_what-changed_section_missing

```text
ERROR H10 docs/lab/engineering/rounds/round4/handoff.md: missing section '## What changed in Round 4'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / section_missing

```text
ERROR H0 docs/lab/engineering/rounds/round3/handoff.md: missing section '## Owner actions'
ERROR H5 MG-092 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-099 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-123 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-127 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-129 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-135 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-294 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-299 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-302 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-314 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-351 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-429 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-431 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-521 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-523 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-526 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-540 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-541 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-567 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-569 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-571 real-validation sub-gate (pending) is not listed under '## Owner actions'
ERROR H5 MG-579 real-validation sub-gate (pending) is not listed under '## Owner actions'
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / stale_checkpoint

```text
ERROR H8 newest checkpoint 2099-01-01-01.md has no 'Next action' line
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / status_without_HOLD

```text
ERROR H1 status does not state the release HOLD
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / status_without_preview

```text
ERROR H1 status does not state the research preview
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / ledger-round3-only

```text
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
```

### handoff / ledger-through-round4

```text
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-611 (30) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
```

### handoff / ledger-round5-pending

```text
info: MG-286 is listed as open work but has passed since the handoff was written
info: MG-375 is listed as open work but has passed since the handoff was written
info: MG-454 is listed as open work but has passed since the handoff was written
info: MG-511 is listed as open work but has passed since the handoff was written
info: MG-551 is listed as open work but has passed since the handoff was written
info: MG-552 is listed as open work but has passed since the handoff was written
info: MG-553 is listed as open work but has passed since the handoff was written
info: MG-554 is listed as open work but has passed since the handoff was written
info: MG-555 is listed as open work but has passed since the handoff was written
info: MG-556 is listed as open work but has passed since the handoff was written
info: MG-557 is listed as open work but has passed since the handoff was written
info: MG-568 is listed as open work but has passed since the handoff was written
info: MG-571 is listed as open work but has passed since the handoff was written
info: MG-579 is listed as open work but has passed since the handoff was written
info: MG-580 is listed as open work but has passed since the handoff was written
info: MG-581 is listed as open work but has passed since the handoff was written
info: MG-610 is listed as Round 4 open work but has passed since the handoff was written
info: later-round records MG-582..MG-869 (288) are outside this Round 3 handoff (MG-001..MG-581); their plan is autocreator.md
info: later-round records MG-612..MG-869 (258) are outside the Round 4 handoff (MG-582..MG-611); their plan is autocreator.md
```

### handoff / ledger-missing

```text
handoff: missing input .autonomy/ledger.json
```

## round5-handoff (replaces scripts/round5_handoff_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| blocked_ledger_record_hidden | 1 | 1 | 1 | 1 | yes |
| clean | 0 | 0 | 0 | 0 | yes |
| e-mail_address | 1 | 1 | 1 | 1 | yes |
| foreign_id_in_table | 1 | 1 | 2 | 2 | yes |
| id_dropped | 1 | 1 | 1 | 1 | yes |
| id_duplicated | 1 | 1 | 2 | 2 | yes |
| ledger_lacks_a_Round_5_id | 1 | 1 | 1 | 1 | yes |
| merged_claimed_without_spec_directory | 1 | 1 | 1 | 1 | yes |
| MG-642_cap_amount_dropped | 1 | 1 | 1 | 1 | yes |
| missing_cited_path | 1 | 1 | 1 | 1 | yes |
| owner_check_key_dropped | 1 | 1 | 1 | 1 | yes |
| owner_hold_OD-4_dropped | 1 | 1 | 1 | 1 | yes |
| pass_claimed_ahead_of_the_ledger | 1 | 1 | 1 | 1 | yes |
| pre | 0 | 0 | 0 | 0 | yes |
| prompt_attribution | 1 | 1 | 1 | 1 | yes |
| resume_command_dropped | 1 | 1 | 1 | 1 | yes |
| section_missing | 1 | 1 | 1 | 1 | yes |
| stale | 0 | 0 | 2 | 2 | yes |
| status_outside_the_allowed_set | 1 | 1 | 1 | 1 | yes |
| status_without_HOLD | 1 | 1 | 1 | 1 | yes |
| user-profile_path | 1 | 1 | 1 | 1 | yes |
| ledger-round3-only | 0 | 0 | 0 | 0 | yes |
| ledger-through-round4 | 0 | 0 | 0 | 0 | yes |
| ledger-round5-pending | 1 | 1 | 32 | 32 | yes |
| ledger-missing | 2 | 2 | 1 | 1 | yes |

### round5-handoff / blocked_ledger_record_hidden

```text
ERROR R5H4 MG-616 is blocked in the ledger but the handoff says 'merged, record pending'
```

### round5-handoff / e-mail_address

```text
ERROR R5H8 docs/lab/engineering/rounds/round5/handoff.md:82 e-mail address
```

### round5-handoff / foreign_id_in_table

```text
ERROR R5H2 MG-620 has no row in the Round 5 features table
ERROR R5H2 MG-700 is not a Round 5 ID (MG-612..MG-643)
```

### round5-handoff / id_dropped

```text
ERROR R5H2 MG-620 has no row in the Round 5 features table
```

### round5-handoff / id_duplicated

```text
ERROR R5H2 MG-619 appears more than once in the Round 5 features table
ERROR R5H2 MG-620 has no row in the Round 5 features table
```

### round5-handoff / ledger_lacks_a_Round_5_id

```text
ERROR R5H2 MG-630 is not in the ledger although the ledger declares Round 5
```

### round5-handoff / merged_claimed_without_spec_directory

```text
ERROR R5H4 MG-633 claims 'merged, record pending' but no specs/633-mg-633-* directory is on this tree
```

### round5-handoff / MG-642_cap_amount_dropped

```text
ERROR R5H5 the MG-642 owner-hold line states no USD spend cap
```

### round5-handoff / missing_cited_path

```text
ERROR R5H7 cited path scripts/nope.py does not exist
```

### round5-handoff / owner_check_key_dropped

```text
ERROR R5H5 owner check BLIND-LISTENING-R5 is not listed under '## Owner holds'
```

### round5-handoff / owner_hold_OD-4_dropped

```text
ERROR R5H5 '## Owner holds' does not name OD-4
```

### round5-handoff / pass_claimed_ahead_of_the_ledger

```text
ERROR R5H4 MG-615 claims pass but the ledger state is pending
```

### round5-handoff / prompt_attribution

```text
ERROR R5H6 one-shot prompt carries attribution text
```

### round5-handoff / resume_command_dropped

```text
ERROR R5H6 resume block lacks 'python -I scripts/round5_handoff_check.py'
```

### round5-handoff / section_missing

```text
ERROR R5H1 docs/lab/engineering/rounds/round5/handoff.md: missing section '## Known follow-ups'
```

### round5-handoff / stale

```text
info: MG-615 has passed in the ledger since the handoff was written (handoff: 'merged, record pending')
info: MG-633 has a spec directory on this tree now (handoff: 'pending merge'); merged since?
```

### round5-handoff / status_outside_the_allowed_set

```text
ERROR R5H3 MG-615 status 'done' is not one of: pass, merged, record pending, pending merge, owner hold, blocked, in progress
```

### round5-handoff / status_without_HOLD

```text
ERROR R5H1 status does not state the release HOLD
```

### round5-handoff / user-profile_path

```text
ERROR R5H8 docs/lab/engineering/rounds/round5/handoff.md:82 user-profile path
```

### round5-handoff / ledger-round5-pending

```text
ERROR R5H4 MG-612 claims pass but the ledger state is pending
ERROR R5H4 MG-613 claims pass but the ledger state is pending
ERROR R5H4 MG-614 claims pass but the ledger state is pending
ERROR R5H4 MG-615 claims pass but the ledger state is pending
ERROR R5H4 MG-616 claims pass but the ledger state is pending
ERROR R5H4 MG-617 claims pass but the ledger state is pending
ERROR R5H4 MG-618 claims pass but the ledger state is pending
ERROR R5H4 MG-619 claims pass but the ledger state is pending
ERROR R5H4 MG-620 claims pass but the ledger state is pending
ERROR R5H4 MG-621 claims pass but the ledger state is pending
ERROR R5H4 MG-622 claims pass but the ledger state is pending
ERROR R5H4 MG-623 claims pass but the ledger state is pending
ERROR R5H4 MG-624 claims pass but the ledger state is pending
ERROR R5H4 MG-625 claims pass but the ledger state is pending
ERROR R5H4 MG-626 claims pass but the ledger state is pending
ERROR R5H4 MG-627 claims pass but the ledger state is pending
ERROR R5H4 MG-628 claims pass but the ledger state is pending
ERROR R5H4 MG-629 claims pass but the ledger state is pending
ERROR R5H4 MG-630 claims pass but the ledger state is pending
ERROR R5H4 MG-631 claims pass but the ledger state is pending
ERROR R5H4 MG-632 claims pass but the ledger state is pending
ERROR R5H4 MG-633 claims pass but the ledger state is pending
ERROR R5H4 MG-634 claims pass but the ledger state is pending
ERROR R5H4 MG-635 claims pass but the ledger state is pending
ERROR R5H4 MG-636 claims pass but the ledger state is pending
ERROR R5H4 MG-637 claims pass but the ledger state is pending
ERROR R5H4 MG-638 claims pass but the ledger state is pending
ERROR R5H4 MG-639 claims pass but the ledger state is pending
ERROR R5H4 MG-640 claims pass but the ledger state is pending
ERROR R5H4 MG-641 claims pass but the ledger state is pending
ERROR R5H4 MG-642 claims pass but the ledger state is pending
ERROR R5H4 MG-643 claims pass but the ledger state is pending
```

### round5-handoff / ledger-missing

```text
round5 handoff: missing input .autonomy/ledger.json
```

## evaluation-protocol (replaces scripts/evaluation_protocol_check.py, tests/scripts/test_evaluation_protocol_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| accessibility_evidence_class | 1 | 1 | 1 | 1 | yes |
| accessibility_result_filled | 1 | 1 | 1 | 1 | yes |
| accessibility_without_source | 1 | 1 | 1 | 1 | yes |
| automation_as_user_study | 1 | 1 | 1 | 1 | yes |
| clean | 0 | 0 | 0 | 0 | yes |
| filled_status_in_protocol | 1 | 1 | 1 | 1 | yes |
| forbidden_claim | 1 | 1 | 1 | 1 | yes |
| goodrecord | 0 | 0 | 0 | 0 | yes |
| missing_marker | 1 | 1 | 1 | 1 | yes |
| missing_section | 1 | 1 | 1 | 1 | yes |
| owner_class_with_participant | 1 | 1 | 1 | 1 | yes |
| owner_decision_table_empty | 1 | 1 | 1 | 1 | yes |
| owner_walkthrough_as_research | 1 | 1 | 1 | 1 | yes |
| participant_count_in_protocol | 1 | 1 | 1 | 1 | yes |
| participant_without_consent | 1 | 1 | 1 | 1 | yes |
| record_e-mail | 1 | 1 | 1 | 1 | yes |
| record_forbidden_claim | 1 | 1 | 1 | 1 | yes |
| record_form_field_missing | 1 | 1 | 1 | 1 | yes |
| record_not_performed_without_reason | 1 | 1 | 1 | 1 | yes |
| record_performed_without_date | 1 | 1 | 1 | 1 | yes |
| record_performed_without_revision | 1 | 1 | 1 | 1 | yes |
| record_performer_missing | 1 | 1 | 1 | 1 | yes |
| record_profile_path | 1 | 1 | 1 | 1 | yes |
| too_few_walkthroughs | 1 | 1 | 1 | 1 | yes |
| unknown_source | 1 | 1 | 1 | 1 | yes |
| walkthrough_evidence_class | 1 | 1 | 1 | 1 | yes |
| walkthrough_missing_field | 1 | 1 | 1 | 1 | yes |
| missing-protocol | 2 | 2 | 1 | 1 | yes |

### evaluation-protocol / accessibility_evidence_class

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: accessibility check A1 has evidence class 'guessed' (allowed: automated, owner-walkthrough)
```

### evaluation-protocol / accessibility_result_filled

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: accessibility check A1 result must be pending in the protocol (got 'pass')
```

### evaluation-protocol / accessibility_without_source

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: accessibility check A1 cites no source from S410..S412
```

### evaluation-protocol / automation_as_user_study

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: presents automation or the owner walkthrough as participant research: The scripted journeys form a user study of the studio.
```

### evaluation-protocol / filled_status_in_protocol

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: walkthrough W1 status must be pending in the protocol (got performed)
```

### evaluation-protocol / forbidden_claim

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: forbidden claim 'users preferred' in: Users preferred the new piano roll.
```

### evaluation-protocol / missing_marker

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: Evidence status section lacks the marker sentence 'No participant study is required, and no human result in this protocol has been observed.'
```

### evaluation-protocol / missing_section

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: missing section '## Forbidden wording'
```

### evaluation-protocol / owner_class_with_participant

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: evidence class owner-walkthrough requires Performer role owner (got 'P2')
```

### evaluation-protocol / owner_decision_table_empty

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: no owner decision rows (OD-E<n>)
```

### evaluation-protocol / owner_walkthrough_as_research

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: presents automation or the owner walkthrough as participant research: The owner walkthrough is participant research for Round 3.
```

### evaluation-protocol / participant_count_in_protocol

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: participant count stated in the protocol: We ran 5 participants through W1.
```

### evaluation-protocol / participant_without_consent

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: participant session without a Consent record C<n>
```

### evaluation-protocol / record_e-mail

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: e-mail address in a record (use a role or pseudonym)
```

### evaluation-protocol / record_forbidden_claim

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: forbidden claim 'users preferred' in: users preferred it.
```

### evaluation-protocol / record_form_field_missing

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: record form lacks field 'Consent record'
```

### evaluation-protocol / record_not_performed_without_reason

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: 'not performed' needs a reason in parentheses
```

### evaluation-protocol / record_performed_without_date

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: performed record needs Date YYYY-MM-DD
```

### evaluation-protocol / record_performed_without_revision

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: performed record needs Source revision (7-40 hex)
```

### evaluation-protocol / record_performer_missing

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: performed record needs Performer role 'owner' or a pseudonym P<n>
```

### evaluation-protocol / record_profile_path

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/records/W1-2026-12-01.md: user profile path in a record
```

### evaluation-protocol / too_few_walkthroughs

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: 5 walkthrough scripts, at least 6 required
```

### evaluation-protocol / unknown_source

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: cited source S419 does not list MG-315 in informs
```

### evaluation-protocol / walkthrough_evidence_class

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: walkthrough W1 evidence class must be owner-walkthrough (got participant-session)
```

### evaluation-protocol / walkthrough_missing_field

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/protocol.md: walkthrough W1 lacks field Preconditions 
```

### evaluation-protocol / missing-protocol

```text
ERROR cannot read inputs: [Errno 2] No such file or directory: '<root>\\docs\\lab\\engineering\\rounds\\round3\\evaluation\\protocol.md'
```

## Self-tests

| Check | Old self-test / harness exit | New `--self-test` exit | Equal |
|---|---|---|---|
| handoff | 0 (`handoff selftest: all 28 defects detected`) | 0 | yes |
| round5-handoff | 0 (`round5 handoff selftest: all 18 defects detected`) | 0 | yes |
| evaluation-protocol | 0 (`evaluation protocol selftest: all 25 defects detected`) | 0 | yes |

Overall: 92 comparisons; every case agrees.
