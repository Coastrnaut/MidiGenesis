# Data model: MG-4060

No stored format changes.

| Shape reason | Code on store, ring, file and command routes | Code in the connect dialog (unchanged) |
|---|---|---|
| empty | `cred.empty` | `connect.key_format` / `empty` |
| too short | `cred.too_short` | `connect.key_format` / `too_short` |
| too long | `cred.too_long` | `connect.key_format` / `too_long` |
| bad characters | `cred.bad_chars` | `connect.key_format` / `bad_characters` |
| key of another provider | `cred.wrong_provider` (new) | `connect.key_format` / `wrong_provider` |
| web address | `cred.web_address` (new) | `connect.key_format` / `url` |

State of a stored key as read for a request: none (`cred.none`), usable (the text), not usable (one code of the table).
