# Data Model: MG-4876

| Entry of the folder | Counts as |
|---|---|
| `manifest.json` at the top | the bundle's |
| a file whose place in the folder is a key of `files` in the manifest | the bundle's, edited or not |
| `tracks`, `variations`, a folder that leads to such a file | the bundle's; what is in it is looked at |
| `.DS_Store`, `Thumbs.db`, `desktop.ini` at any depth | the system's |
| any other file, link or folder (also an empty one) | the person's: one entry, a folder is not entered |
| a folder that cannot be read | the person's |

| When the list is not empty | Result |
|---|---|
| before the export writes | refused, nothing changed |
| before the folders are exchanged | refused, the working folder is removed, the old bundle unchanged |
| after the exchange | the new bundle is in place, the old folder is kept under its working name and named |
