# Contract: lock clear then edit (MG-1610)

| Attempt | Caller | Kind | Result |
|---|---|---|---|
| clear + edit | person | lock_change | `ws.service.lock_change_content`, nothing stored |
| clear | agent | lock_change | `ws.service.not_permitted`, nothing stored |
| clear | person | manual_edit | `ws.service.locked`, nothing stored |
| clear only | person | lock_change | stored; author "user", operation lock_change |
| edit unlocked note | person | manual_edit | stored |
