# Data model: MG-4859

Nothing new is stored. States of a song file that can't be read:

| State | How it is told | Answer |
|---|---|---|
| held | Windows answers sharing violation, lock violation or "cloud file in use" | try again up to 5 s (window's thread 1 s), then `ws.open.held` |
| only online | Windows answers one of eight cloud-file errors to a read of the first byte | `ws.open.online_only` at once |
| anything else | any other answer | as before (MG-4909, MG-5015) |
