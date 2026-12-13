# Data model

| Code | Meaning | Count |
|---|---|---|
| `midi.header_length_wrong` | the length in the file header is wrong | 1 |
| `midi.chunk_length_wrong` | the length of a track is wrong | 1 |
| `midi.track_cut` | the rest of a track cannot be read | bytes not read |
| `midi.track_end_missing` | a track has no end mark | 1 |
| `midi.bytes_skipped` | bytes after the end mark or between chunks | bytes |
| `midi.track_count_wrong` | the header names another number of tracks | difference |
| `midi.open_note_closed` | notes without an end, closed at the end of their track | notes |

A loss also has a message, a track (1-based in the text, none for the whole file) and the place in the file (the first byte concerned).
