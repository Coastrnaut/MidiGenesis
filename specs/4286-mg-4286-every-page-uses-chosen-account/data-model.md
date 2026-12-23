# Data model: MG-4286

Nothing new is stored. The choice of MG-4281 (Credential Manager, Key file, Unusable) now also decides what the account pool shows:

| Choice | Active account of the pool | Shown source | Gate |
|---|---|---|---|
| Key file, account usable | that account | your selection, or the file's first account | open |
| Key file, all accounts rejected | none | as before | closed: every account was rejected |
| Credential Manager, stored | none | Credential Manager | open |
| Credential Manager, not stored | none | none | closed: no API key stored |
| Unusable | none | none | closed: account, file and reason |

An announced move of Compose to the next account changes the active account and not the choice, as before.

## Failure code

`status.account_unusable`: the chosen account cannot be used, so nobody was asked. The announcement carries the reason.
