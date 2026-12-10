# Data Model: MG-1093b

| Entity | Fields / rule | Constraints |
|--------|---------------|-------------|
| Name component | bytes between `/` (import) or the whole export name | UTF-8 |
| Device base | component up to the first `.`, trailing spaces removed, ASCII lower-cased | compared with the FR-001 set |
| Export name | result of the export rule | 1..100 bytes, valid UTF-8, no control/DEL/reserved character, no leading or trailing `_ . space`, not a device base (else `_` prefix, 101 bytes at most) |
| Archive entry name | import rule input | unchanged limits (240 bytes etc.) plus FR-001 device bases refused |
| Containment answer | inside / outside | outside when any existing component below the folder is a link whose chain ends missing (40-hop bound; exceeding it is outside) |
