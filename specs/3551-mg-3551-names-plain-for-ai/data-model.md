# Data model

| Item | Rule |
|---|---|
| name for the AI | one line, valid UTF-8, at most 200 bytes, redacted; never saved |
| plain track name | not empty, at most 64 bytes, unchanged by the cleaning |
| sent track name | a plain name as it is; else `<cleaned, cut> #<track id>`, at most 64 bytes; an empty one `track #<track id>`; a further ` #2`, ` #3` while another track has that name |
| key, roman numeral, chord name | one line, at most 64 bytes |
