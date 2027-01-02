# Contract: the local server token (MG-4613)

## Codes

| Code | When | Stored? |
|---|---|---|
| `cred.token_invalid` | anything but 1 to 512 characters from `!` to `~` after trimming | no, old kept |
| `cred.token_needs_tls` | the address is `http` to a host that is not loopback | no, old kept |
| the store's own `cred.*` code | the credential store refuses the write, or does not hold the token afterwards (`cred.write_failed`) | no, old kept; text masked |

With a refusal at the same address the other fields are saved; at another address the old connection stays as it was.

## Where it is kept and sent

`MidiGenesis/compatible-token/<host>:<port>` in the platform credential store. Sent as `Authorization: Bearer <token>` only
in requests to that host and port. Never in the settings file, a project, an archive, a transcript, a call record or a
log line (masked).

## Texts (all new; each **waits for the owner's yes**, step B)

| Where | Proposed text |
|---|---|
| Field label | `Server &token (optional):` |
| Field accessible name | `Local server token` |
| Field description | `Only if your server requires a token. It is kept in the computer's credential store for this address, never in the settings file, and sent only to this server.` |
| Stored line | `A token is stored for this address.` / `No token is stored for this address.` |
| After Save | `Token stored for <host>:<port>.` |
| Address changed | `The token for <host>:<port> was removed because the address changed.` |
| `cred.token_invalid` | `Token not stored: a token has 1 to 512 characters, without spaces or special letters. The old token is kept.` |
| `cred.token_needs_tls` | `Token not stored: this address is on another computer without https, so the token would travel unencrypted. Use an https address.` |
| the store refused, another address typed | `Nothing was changed: the token could not be stored (<reason>). The old address and its token are kept.` |
| the old token could not be deleted | `Token stored for <host>:<port>. The old token for <host>:<port> could not be deleted; it is still stored in <store>.` |

Fallback (owner declines): no field; docs/guides/ai-composer.md says the token is read from that target when present and
that MidiGenesis has no field to store it, and the message of local_detect.cpp for a server that asks for a token becomes
`The local server requires a token. MidiGenesis can't store one yet; turn off the requirement in the server or use another
server.` (also a new text).
