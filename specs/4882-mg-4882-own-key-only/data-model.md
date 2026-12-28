# Data model: MG-4882

Nothing new is stored. `RingKey::mark` (MG-4683) is read.

| Entry's check value | Stored key | Result |
|---|---|---|
| none | any | as before |
| there | the entry's own | the request goes on |
| there | another | `keyring.other_key`; nothing changes |
| there | none, or not readable | as before: the key counts as missing |
