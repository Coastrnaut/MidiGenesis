# Quickstart: MG-1377 validation

Offline only: an in-process mock provider and fake key labels; nothing is sent anywhere and no key file is read.

From the slot root, after the build agent has built `mg_core_tests` (Release, through the build token):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0091\.|^core\.r6_multikey_"
```

Expected:

- `backlog.cap_0091.ac01_credit_refusal_one_subsequent_key` prints `keyring_carryover_check: OK ac01` (mock counts 2
  calls; the third and later tries are refused with `keyring.carryover_used`; mismatch and wrong-key tries refused).
- `backlog.cap_0091.ac02_timeout_never_replays` prints `keyring_carryover_check: OK ac02` (1 call, worst case held, no
  carry-over; an unconfirmed credit refusal stores none either).
- `backlog.cap_0091.ac03_integer_accounting_matches` prints `keyring_carryover_check: OK ac03` (every amount equals the
  independent integer count after reload; an MG-871 ledger without carry-overs saves byte-identically).
- `core.r6_multikey_*` unchanged and passing.

See [contracts/carryover.md](contracts/carryover.md) and [data-model.md](data-model.md).
