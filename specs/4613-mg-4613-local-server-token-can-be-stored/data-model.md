# Data model: MG-4613

| Item | Rule |
|---|---|
| Token target | `MidiGenesis/compatible-token/<host lower-case>:<port or scheme default>` (`compatibleTokenTarget`, unchanged) |
| Token | trimmed; 1..512 characters from `!` to `~`, checked by the write and by every store; stored only in the credential store |
| Address change | another server -> old targets removed after a typed token was stored and read back; same server -> kept until a new token is stored |
| Names of one server | localhost, 127.0.0.1 and [::1] on one port: three targets, deleted together |

Save local connection with a token: validate address -> validate token -> write -> read back -> remove old targets -> clear
field. A refusal at the token step removes nothing; at the same address the other fields are saved, at another none.
