# Data model: MG-4847

| Item | Fields | Rule |
|---|---|---|
| Key map entry | name, keys that sound, tested keys, shift | unchanged, `mg.kit.keymap/1` |
| Found lane | the entry, or none | exact name, else code, else number; two entries with one number: none |
| `keymap_unused` | text | in the answer of the sound check only when the map is for the other dialect; also given as `reason` |
| `sound.reason` in `post.json` | text | the same sentence |

No stored format changes. Old records are read as before.
