# Contract: send rights confirmation (MG-3449)

## Codes (refusals; nothing is sent, no call record is opened)

| Code | When |
|---|---|
| `send.rights_declined` | the person answered No or closed the rights question |
| `send.rights_unconfirmed` | a transport got an imported request with no confirmation, or one naming another request text sha256 |
| `send.rights_record_failed` | the confirmation line could not be written |

## Record `mg.send_rights/1`

File `send-rights.jsonl`, one line per confirmation, in:

- Claude API route: `<route folder>/projects/<projectKey(projectId)>/send-rights.jsonl`
- Claude Code route: `<transport project folder>/send-rights.jsonl`

```json
{"schema":"mg.send_rights/1","origin":"smf-import","score_hash":"<hex>","request_sha256":"<hex>","statement":"send-rights-v1","route":"<route label>","at":1766300000}
```

## Question (statement `send-rights-v1`)

Title "Imported song". Text names the song, the import source (a MIDI file or a song text) and the route label, and
asks: "Do you have the right to send this imported material to <route>?". Buttons Yes and No; No is the default and
the escape button. Accessible name "Confirm you may send this imported song". Asked once per send.

## Unchanged

Request text bytes, the `mg.studio_api_call/1` and CLI call record bytes, the `mg.studio_api_consent/1` and CLI consent
records, and every own-song path.
