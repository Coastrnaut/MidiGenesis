# Data model

| Code | Property | Limit | Unit |
|---|---|---|---|
| `io.too_large`, `midi.too_large` | size of the file | 67108864 | bytes |
| `midi.too_many_tracks` | tracks in the header | 256 | tracks |
| `midi.too_many_events` | events in all tracks | 4000000 | events |
| `midi.tick_overflow` | time of an event | 1099511627776 | ticks |
| `midi.meta_too_large`, `midi.sysex_too_large` | one message | 1048576 | bytes |
