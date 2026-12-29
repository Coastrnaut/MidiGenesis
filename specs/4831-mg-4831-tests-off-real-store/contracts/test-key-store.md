# Contract: test key store and real-store test

## Settings (tests only)

| Setting | Meaning |
|---|---|
| `MG_NO_LIVE_CALLS=1` | this is a test run (MG-3774); needed for every test store |
| `MIDIGENESIS_KEYRING_TEST_PREFIX` | names below `MidiGenesis/test/`, ending in `/`; anything else counts as not given |
| `MIDIGENESIS_KEYRING_TEST_LEDGER` | the test's key-ring record; its keys lie in `<record>.test-vault` |
| `MIDIGENESIS_KEYRING_TEST_REAL_STORE=<folder>` | the test's own folder, which must hold the record; Windows, only with a valid prefix and no test record: the real store below that prefix. Set only by the real-store test |
| `MG_GATE_RUN=1` | set by `cmake/gate.cmake` for its steps |

## Codes

| Code | Exit | When | Message |
|---|---|---|---|
| `studio.host.no_key_store` | 7 | a valid prefix without the test-run mark | "a test key prefix works only in a test run (MG_NO_LIVE_CALLS=1)" |
| `studio.host.no_key_store` | 7 | a valid prefix without a test record | "a test key prefix needs MIDIGENESIS_KEYRING_TEST_LEDGER; no key store was opened" |
| `cred.test_keys_only` | 5 | a key without the made-up mark | "this test key store takes only made-up keys that start with sk-ant-test-; the key was not stored" |
| `keyring.test_record_only` | 7 | with a test store: the record is outside the test's folder, or it is the person's | "this is a test key store: it works only with a key-ring record inside the test's own folder, so the record was not opened. To use your own keys, remove MIDIGENESIS_KEYRING_TEST_PREFIX from the environment" |

No message holds any part of a key.

With a test store in use every `studio keys` command adds this warning: "this is a test key store: its keys are made up and none of your own keys
are shown or changed. If you did not start a test, remove MIDIGENESIS_KEYRING_TEST_PREFIX from the environment".

## CTest

| Test | What |
|---|---|
| `real.windows_credential_store` | the only test of the real Windows stores; label `real_credential_store`, lock `windows-credential-store` |
| `real.windows_credential_store_clean` | its clean-up step (CTest fixture), same label; removes entries of ended runs |
| `build.tests_off_real_store` | no other test source names a Windows credential call or opens the real Windows store; the two above start nothing outside the gate and CI |

## What `build.tests_off_real_store` looks for in a test source

- a call of `CredRead`, `CredWrite`, `CredDelete` or `CredEnumerate`, with any ending, or the header `wincred.h`;
- `makeWindowsCredentialApi`, the real Windows calls behind the store;
- `makePlatformCredentialStore`, the computer's default store;
- `WindowsCredentialStore` created with nothing given to it (`()`, `{}` or a variable without arguments): that is "without a stand-in";
- the setting `MIDIGENESIS_KEYRING_TEST_REAL_STORE`.

The allowed lines are written out in the check, each with its file. Any other line, also in the same file, fails.
