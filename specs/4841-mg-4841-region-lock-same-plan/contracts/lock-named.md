# Contract: the refusal names the lock (MG-4841)

Default wording for the owner. Code `ws.service.locked`, first words unchanged.

| Case | Text |
|---|---|
| usual | `lock changes need kind lock_change; this change clears region:rl1 (reason: approved riff)` (as today) |
| a lock moves between parts of one name | `lock changes need kind lock_change; this change clears track 'Lead' (id 5) and sets track 'Lead' (id 9)` |
| a lock set or taken off on one of two parts of one name | `lock changes need kind lock_change; this change clears track 'Lead' (id 5)` |
| the same for sections | `...; this change clears section 'Chorus' at bar 5 and sets section 'Chorus' at bar 13` |
