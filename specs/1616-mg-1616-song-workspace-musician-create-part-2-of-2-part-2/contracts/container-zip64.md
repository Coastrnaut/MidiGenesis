# Contract: archive container large form (MG-1616 slice)

- `writeContainer(target, entries)` unchanged signature and bytes under 4 GiB - 1; no longer returns
  `ws.archive.too_large` for size alone.
- `writeContainer(target, entries, ContainerWriteOptions{zip64Threshold})`: test parameter; default 0xFFFFFFFF.
- `readContainerDirectory` reports 64-bit sizes/offsets for large-form archives; errors unchanged
  (`ws.archive.format`, `ws.archive.limit`). `ContainerLimits::maxArchiveBytes` default unchanged (4 GiB - 1).
