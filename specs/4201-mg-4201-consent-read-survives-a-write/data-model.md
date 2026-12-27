# Data model: MG-4201

There are no new entities or fields. The consent store file and ConsentStoreOptions (lockWait, lockStep) are unchanged.
A read ends in one of these outcomes:

| Store state | Result | Waits |
|---|---|---|
| Missing | Empty snapshot (no consent) | No |
| Existence check fails | ws.consent.store_io "cannot be read: ..." | No |
| Exists, opens on some try within lockWait | The snapshot | Until it opens |
| Exists, never opens within lockWait | ws.consent.store_io "the consent store cannot be opened" | lockWait |
| Opens, but is not a valid store | ws.consent.store_damaged | No |
