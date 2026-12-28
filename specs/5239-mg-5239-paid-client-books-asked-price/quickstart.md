# Quickstart: how to check this feature

Nobody starts `real_validation` or `mg_real_run` by hand (FR-019). Everything below runs through the automatic tests, with stand-ins.

Not before the engineering lead gives the word: configure once, then build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` through the build pool, then:

```text
ctest --preset agent-ninja-release -R "key_ring|keyring|multikey|failover_policy|provider_budget_sqlite|real_validation_(authz|budget)|keys_panel|keys_cli|busy_key_ring" -j 8 --timeout 900
```

`test_real_validation_connect` isn't run by an agent; the gate runs it.

| What | Test | Expected |
|---|---|---|
| Story 1 | `test_real_validation_budget`, the cases `booksTheAnsweringModel` and `anErrorThatIsNotFreeKeepsItsWorstCase` | amounts as worked out by hand |
| Story 2 | `core.key_ring_file` (two threads and two programs) | nothing lost, 400 of 400 |
| Story 3 | `test_real_validation_authz`, `noSafeLookingOptionReachesAKey` | 0 reads, 0 files, 0 connections, safety stop never used |
| Story 4 | `core.failover_policy_standalone` | amounts as worked out by hand |

| Story 5 | `test_real_validation_authz`, `withoutTheMoneyLockNoKeyIsRead`; `test_real_validation_budget`, `theMoneyLockFailsInTheMiddle` | exit 3, 0 keys, 0 requests |

Red first: on the commit with only the tests, each of the five rows fails for the reason that spec.md names.

The planted faults (tasks.md) are patches outside the repository. They run only after the owner has agreed.
