# Data Model: MG-5379

Nothing new is stored.

| Value | Parts | Rule |
|---|---|---|
| Promotion preview (MG-3025) | candidate, base, target, changes, conflicts or the code why they are unknown | base is the last shared version |
| List for the window | text, version of the branch | made anew when the preparation was made on another version |
| Choice | alternative, stage or nothing | nothing after Enter, Esc, Cancel or closing the window |

Steps: list shown -> nothing (end) | alternative (new branch, the active one untouched) | stage -> prepared on the same version ->
question of MG-5350 -> stored; prepared on another version -> new list shown.
