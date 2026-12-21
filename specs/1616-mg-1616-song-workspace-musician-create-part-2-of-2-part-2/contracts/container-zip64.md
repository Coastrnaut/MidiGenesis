# Contract: archive container large form (MG-1616 slice)

- `writeContainer(target, entries)`: unchanged signature, bytes and `ws.archive.too_large` refusal over 4 GiB - 1.
- `writeContainer(target, entries, ContainerWriteOptions{maxBytes, zip64Threshold})`: `maxBytes` (default 4 GiB - 1) is the
  cap; `zip64Threshold` (default 0xFFFFFFFF) is for tests.
- `readContainerDirectory` reports 64-bit sizes/offsets for large-form archives; errors unchanged
  (`ws.archive.format`, `ws.archive.limit`). `ContainerLimits::maxArchiveBytes` default unchanged (4 GiB - 1).
