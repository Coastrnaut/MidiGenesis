# Data model: recovery file

Unchanged. A record is `MGJ1 <length> <check sum>`, a line break, the song in one line, a line break.

| State of a record | Counts |
|---|---|
| length and check sum fit, whatever follows | yes |
| length goes past the end of the line or of the file | no |
| check sum does not fit | no |
| header without a line break before the next header text | no |
| length 0 | no (a song is never empty text) |
