# Data Model: Rebuilding the song library keeps a damaged list

| Item | Rule |
|---|---|
| Damaged library | exists, but cannot be read, is too large, is no JSON or has an unknown form |
| Kept copy | same bytes, same folder, never replaces a file, at most 99 in one second |
