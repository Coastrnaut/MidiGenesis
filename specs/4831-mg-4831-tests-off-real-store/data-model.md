# Data Model: MG-4831

| Thing | Form | Rule |
|---|---|---|
| Made-up key | starts with `sk-ant-test-` | the only kind the test key store accepts |
| Test key store | folder `<test record>.test-vault`, one file per key | file name: 32 hex characters of the SHA-256 of prefix and label |
| Real-store test name | `MidiGenesis/test/real-store/<process>-<start time>-<random>/<part>/<label>` | process and start time decimal, random 16 hex characters |

## Which store a key command opens

| Prefix valid | `MG_NO_LIVE_CALLS=1` | Test record | Real-store setting | Store |
|---|---|---|---|---|
| no | any | any | any | the person's, behind MG-4741's guard (unchanged) |
| yes | no | any | any | refused, `studio.host.no_key_store` |
| yes | yes | no | not `1`, or not Windows | refused, `studio.host.no_key_store` |
| yes | yes | no | `1`, Windows | the real Windows store below the test prefix; the record must be named with `--ledger` |
| yes | yes | yes | any | the test key store |

## States of an entry of the real-store test

written by a living run → removed by that run; or its run ended → removed by the clean-up step, or by the next run's start.
