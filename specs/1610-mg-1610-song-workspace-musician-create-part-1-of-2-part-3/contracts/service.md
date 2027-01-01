# Contract: lock clear then edit (MG-1610)

| Attempt | Caller | Kind | Result |
|---|---|---|---|
| clear + edit | person | lock_change | `ws.service.lock_change_content`, nothing stored |
| clear | agent | lock_change | `ws.service.not_permitted`, nothing stored |
| clear | person | manual_edit | `ws.service.locked`, nothing stored |
| clear | person | mgl_compile, merge, approval | `ws.service.locked`, nothing stored |
| clear | command line without the flag | lock_change | `ws.service.lock_override_required`, nothing stored |
| clear only | command line with the flag | lock_change | stored; author = the override author of its driver (MG-1226) |
| undo of the lock | person | undo | stored; the lock is gone, the note unchanged (MG-4688) |
| clear only | person | lock_change | stored; author "user", operation lock_change |
| edit unlocked note | person | manual_edit | stored |
