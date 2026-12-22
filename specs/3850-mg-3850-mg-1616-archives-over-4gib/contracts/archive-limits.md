# Contract: archive limits (MG-3850)

| Situation | Before | After |
|---|---|---|
| export of an archive of 4 GiB or more, default settings | ws.archive.too_large ("would exceed 4 GiB") | written (ZIP64 records where needed) |
| export over 64 GiB | ws.archive.too_large | ws.archive.too_large ("would exceed 64 GiB") |
| import of an archive of 4 GiB or more, default limits | ws.archive.limit | imported |
| import over 64 GiB | ws.archive.limit | ws.archive.limit |
| archive under 4 GiB | bytes as written | the same bytes |
| ZIP64 extra length differs from the marked fields | read | ws.archive.format |
