# Contract: stored keys under `MG_NO_LIVE_CALLS=1`

- Code: `cred.live_refused`.
- Message: `MG_NO_LIVE_CALLS=1 is set: this run may use only test keys (names below MidiGenesis/test/); the stored key was not
  read or changed` (one line). It holds no key and no target.
- Read, "is there a key" and "is it this key": the answer for an empty store, no log line.
- Write and delete: fail with the code. A malformed key or key-ring label keeps its earlier code and is answered first.
- Windows, Keychain and Secret Service stores: the rule holds with any backend, a stand-in included.
- `midigenesis_ws studio keys ...`: a refused add or remove ends with the exit status of the other `cred.*` codes (validation).
- "Remove key" in the studio (account page, model manager): shows the refusal.
- Variable absent or not exactly `1`: calls, answers, codes and messages as before.

Test seams (no product caller): a backend passed to the Windows store; a factory for the platform store.
