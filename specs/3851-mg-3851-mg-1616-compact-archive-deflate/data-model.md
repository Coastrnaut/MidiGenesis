# Data model: MG-3851

- **ContainerWriteOptions.deflate** (bool, default false): compress each entry when the result is smaller, the entry is
  at most 256 MiB and uncompressed / compressed <= 100; else store it.
- **Entry fields** for a compressed entry: method 8, version needed 20 (45 when ZIP64), flags bit 11 only (bits 1-2
  "normal" = 0), CRC-32 of the uncompressed bytes, compressed size, uncompressed size.
- **ArchiveRequest.compact** (bool, default false) -> ContainerWriteOptions.deflate.
- **Inflate result**: bytes or ws.archive.deflate with reason text (see research.md list).
