# Contract: compact archives (MG-3851)

| Interface | Behaviour |
|---|---|
| `midigenesis_ws export DIR --out FILE.mgarchive --compact` | writes a compact archive; the output line says "compact"; `--compact` with any other format is a usage error (exit 2) |
| same without `--compact` | unchanged bytes and output |
| import of an archive with method-8 entries | accepted; entries inflated with CRC and size checks |
| import of a damaged method-8 entry | ws.archive.deflate or ws.archive.crc; nothing created |
| import of any other method | ws.archive.method (unchanged) |
