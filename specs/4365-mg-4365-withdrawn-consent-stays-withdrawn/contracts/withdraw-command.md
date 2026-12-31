# Contract: `studio consent withdraw`

Decided by the lead on 2026-12-23: it only makes things stricter, so it needs no question.

It takes back every consent of the consent place that the command line uses. It takes no song and no name of a provider. With `--dry-run` it shows
what it would withdraw and writes nothing. It writes one entry `covers: all`, `actor: cli` ([withdrawal-record.md](withdrawal-record.md)) and then
removes the old entries of the shared consent file.

## Answer

| Field | Values |
|---|---|
| `withdrawn` | true only when the entry is safely stored |
| `kinds` | list of `kind` and `count`: `provider`, `mock_replay`, `ai_verbs`, `claude_code`, `song_batch`; `count` is missing where it can't be known (always for `song_batch`) |
| `not_stored` | list of `what` and `reason`; empty when all went well. `what`: `withdrawal`, or a kind whose old entries stayed |

## Words

| Case | Text | Exit |
|---|---|---|
| stored | `All consents were withdrawn: 2 for AI providers, 1 for mock and replay, 3 songs for the AI verbs, 1 song for Claude Code, and every approved song batch. The next request asks again. A request that is already on its way in another program is not stopped.` | 0 |
| no consent found | `There was no consent to withdraw. Approvals of song batches, if there are any, no longer count.` | 0 |
| stored, old entries stayed (added) | `Old entries for <kind> could not be removed: <reason>. This version no longer uses them; an older version of MidiGenesis might.` | 0 |
| not stored, the shared file could be written | `The withdrawal was not stored: <reason>. The consents for AI providers and for mock and replay were removed; those for the AI verbs, for Claude Code and for song batches still count. When the cause is gone, run the command again.` | 8, `studio.consent.withdrawal_not_stored` |
| neither | `The withdrawal was not stored: <reason>. Your consents still count. When the cause is gone, run the command again.` | 8, `studio.consent.withdrawal_not_stored` |

- `<reason>` is the system's reason with the file's name, never a full path, a key, an account or a song's name.
- The entry is written even when no consent was found: the approvals of song batches can't be seen from here.
- When a count can't be read, the kind is named without a number. That doesn't stop the withdrawal, and no count waits for a file that another program
  has in use. Only `--dry-run` waits for it, because it withdraws nothing.
- A window started with a settings file of its own has its own consent place. The help text says so.
- When the consent place was given (`MIDIGENESIS_CONSENT_STORE`), only what lies in its folder is counted. Without one, the songs' consents in the
  studio's data folder of the same user are counted too.
