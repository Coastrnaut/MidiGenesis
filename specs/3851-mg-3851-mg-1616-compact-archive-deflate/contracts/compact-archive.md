# Contract: compact archives (MG-3851)

| Interface | Behaviour |
|---|---|
| `mgws export DIR TARGET.mgarchive --compact` (workspace command line) | writes a compact archive; output line says "compact" |
| same without `--compact` | unchanged bytes and output |
| import of an archive with method-8 entries | accepted; entries inflated with CRC and size checks |
| import of a damaged method-8 entry | ws.archive.deflate or ws.archive.crc; nothing created |
| import of any other method | ws.archive.method (unchanged) |
