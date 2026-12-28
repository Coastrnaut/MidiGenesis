# Quickstart: how to check this feature

Nobody starts `real_validation` or `mg_real_run` by hand (FR-019). Everything below runs through the automatic tests, with stand-ins.

Not before the engineering lead gives the word: configure once, then build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` through the build pool, then:

```text
ctest --preset agent-ninja-release -R "key_ring|keyring|multikey|failover_policy|provider_budget_sqlite|real_validation_(authz|budget)|keys_panel|keys_cli|busy_key_ring|fullsong\.fsc_|claude_messages|test_stream|mg5240" -E "<the lead's list>" -j 8 --timeout 900
```

The lead's list is the pattern in `C:/GIT/MidiGenesis-tmp/NOT-OUTSIDE-THE-GATE.txt`. It leaves out what only the gate runs, because it starts the real studio with a person's settings or writes into the key store of the computer. Of this feature's tests these are
`test_real_validation_connect`, `cli.r6_studio_keys*`, `test_credentials*`, `qt.r7_credential_store`, `backlog.mg_4535.ac02` and `governance.r6_multikey_redaction`. `test_local_compatible` is on the list too, but may run by itself from a version that holds 318730f2af and c168401fbb: it keeps its keys in memory and asks only this computer.

| What | Test | Expected |
|---|---|---|
| Story 1, an answer that can't be used | `test_real_validation_budget`, `anAnswerThatCantBeUsedNamesItsModel`; `test_claude_messages`, `test_stream`, `test_streaming_claude`, `test_local_compatible`; `core.mg5240_limits` | the name is kept on every connection; the higher price; no limit gets lower |
| Story 1 | `test_real_validation_budget`, the cases `booksTheAnsweringModel`, `anErrorThatIsNotFreeKeepsItsWorstCase` and `theRunStopsAfterAnotherModelsAnswer`; `fullsong.fsc_other_model` | amounts as worked out by hand; no second request; exit 3 |
| Story 2 | `core.key_ring_file` (two threads and two programs) | nothing lost, 400 of 400 |
| Story 2, scenarios 7 to 9 | `test_real_validation_budget`, `aDearAnswerWhileTheKeyListIsBusy` and `anotherSharesFileCantBeRead`; `fullsong.fsc_missing_amount`, `fullsong.fsc_missing_damaged`, `fullsong.fsc_missing_lost`, `fullsong.fsc_missing_old`, `fullsong.fsc_damaged_share` | the amount is on the key after the next start; the file is named |
| Story 3 | `test_real_validation_authz`, `noSafeLookingOptionReachesAKey` | 0 reads, 0 files, 0 connections, safety stop never used |
| Story 4 | `core.failover_policy_standalone` | amounts as worked out by hand |
| Story 5 | `test_real_validation_authz`, `withoutTheMoneyLockNoKeyIsRead`; `test_real_validation_budget`, `theMoneyLockFailsInTheMiddle` | exit 3, 0 keys, 0 requests |

Red first: on the commit with only the tests, each row fails for the reason that spec.md names. Rows of a test whose name starts with "guard" were right before and stay green; they turn red only with a planted fault. The first line of each log names the commit.

The planted faults (tasks.md) are patches outside the repository. They run only after the owner has agreed.
