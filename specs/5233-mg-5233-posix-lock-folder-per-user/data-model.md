# Data model: MG-5233

| Thing | Where | Form |
|---|---|---|
| Lock folder, macOS | the user's folder that the system names, plus `midigenesis-locks` | folder, owner = the user, mode 0700 |
| Lock folder, Linux and others | `/tmp/midigenesis-locks-<user number>` | the same |
| Lock file | `<lock folder>/midigenesis-<name>.lock` | empty, mode 0600, locked with `flock` |
| Old lock file | `<temporary folder of the program>/midigenesis-<name>.lock` | the same, form and name as before |

## States of one lock in one program

| State | Files held | Left by |
|---|---|---|
| free | none | asking |
| lock folder's file held | one | the old file is got, or can't exist (R4): **held**; it is taken: back to **free** ("taken"); another error: back to **free** ("could not be made") |
| held | two, or one when there is no usable old place or it is the same folder | release, or the end of the program |

At release the old file goes first, then the other one: each is removed while it is still locked, then unlocked.
