# Data model

## Position (text only, not stored apart)

| Part | Base | Read from | Left out when |
|---|---|---|---|
| entry | 0 | index in `patch.add`, `patch.remove`, `patch.modify` or `findings` | the draft has no such entry: no position at all |
| section | 0 | the start tick (or a finding's bar) and the song's sections | no valid start or bar, or no section there |
| track | - | the entry's `track`, only if the song has that name exactly once | unknown, missing or not text |
| bar | 1 | the start tick and the song's bar map; a finding's `bar` | no valid start or bar |
| beat | 1 | the start tick within its bar | as bar; always for a finding |

## Record

| Field | Where | Meaning |
|---|---|---|
| `issue_text_sha256` | `fsd`, or `issue_text` of a run with the check tool and no study option | hash of the text in use |
| `issue_text_without_positions_sha256` | same | the hash MG-1144 froze |
| `issue_text_in_use_sha256` | checkpoint settings of both kinds of run | a resume with other text is refused |
