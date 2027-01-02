# Contract: MG-1302 session-only key

| Case | What holds |
|---|---|
| The key store does not take a checked key | `ConnectResult::offersSession`; the window shows "Keep it for this session only", "Work offline", "Use a local model", in this order, with the focus on Cancel |
| Any other failure, or no window (command line) | `offersSession` is false and `commit(..., SessionOnly)` refuses or is not offered |
| "Keep it for this session only" | `commit` of the same checked outcome with `KeyCustody::SessionOnly`: the earlier yes must still stand; the record is written first, then consent and settings, the key last; a failure puts everything back, the record last; no request |
| `readClaudeKey` in that window | the session's key first; else the stored one, unless the record is set: `cred.not_confirmed` |
| `testKey` then | `key.not_confirmed`, the tester is not called |
| "Use the stored key", or a key that the person enters | clears the record; when it can't be cleared, the key stays unused and the message names the file. For a key that was just entered: "The new key is stored, but it isn't used yet: a note beside the settings could not be written ({file}). Press "Use the stored key" to try again."; while a key of this session is in use, the message says no button, because the settings don't show it then |
| Closing the window, "Remove key", the permission for Claude revoked (whichever provider is chosen), another key | the session's key is forgotten |
| A batch sent with the session's key (amendment 001) | noted in the settings before it leaves; Stop and Get results use another key for it only after the person's yes |

| Test | Checks |
|---|---|
| backlog.cap_0016.ac01_keep_key_session_only_without_keyrin | a store that refuses before it is asked (the guard of the test run, twice; a keyring that is missing or locked is not proved here), a store that is asked and refuses to take the key (not asked twice), a stop after each step, a failed attempt, search of every file, record cut short, replaced and forgotten, working store, consent file that can't be written, command line |
| backlog.cap_0016.ac01_session_key_in_the_window | the same through the studio window, up to the key a request reads |
| test_ai_connection_e2e withdrawnClaudeForgetsTheSessionKey | the permission for Claude taken back with Claude and with a local model chosen; the local one taken back |
| test_batch_resume sessionKeyBatchAsksForItsAccount, storedKeyBatchIsNotAskedWithASessionKey, sessionKeyBatchWithoutANoteIsNotSent, lostNoteIsAskedAbout, sessionKeyBatchIsNotAskedWithAKeyFile, eachBatchHasItsOwnAnswer, refusedBatchLeavesNoNote; session_key_check lostBatchNotesAreUnknown; test_safe_questions sameAccountOfABatch | amendment 001 |
| test_connect_claude_dialog (four functions) | order, Enter, Esc, Space, other key, accepted model, revoked permission |
