# Contract: `keyring.other_key`

| Where | What happens |
|---|---|
| A paid request over a ring | policy refusal; 0 sent, 0 reserved, 0 records, the same key stays in use |
| `--preflight yes` | verdict `blocked` with the code and the message; `key_loaded` false, `key_masked` empty |
| Listing models over a ring | error code and message; nothing is sent |
| The key changed between check and send | the sender's own answer for a missing key; nothing is sent, the reservation is released |

Message: `the key stored under "NAME" on this computer is not the key that this ring added as "NAME"; another key ring or program stored it, so it is not used and
nothing was sent. Add your key again under a new label, then remove "NAME" from this ring; the other key is kept`.
