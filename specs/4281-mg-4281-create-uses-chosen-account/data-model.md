# Data model: MG-4281

## The choice (derived in memory, nothing new is stored)

| State | When | Key at a send |
|---|---|---|
| Credential Manager | that key was chosen, or no key file and no account is set | the stored Credential Manager key |
| Key file | an account of the loaded key file holds by the rule | the key of the account that is active in the Models panel |
| Unusable | a key file or an account is set and cannot be used | none |

- Worked out again when the key file is loaded, reloaded or left, an account is switched, or the settings changed elsewhere.
- Read on the job's thread at every send.
- All accounts rejected: the pool has no active account, so there is no key either.

## Reasons (shown to the person)

no key file is loaded; the file's own problem (does not exist, could not be read, too large, no account in it); the account is
not in the file; every account of the file was rejected.
