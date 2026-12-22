# Data model: MG-3850

- **kPortableArchiveMaxBytes** = 64 GiB (68,719,476,736 bytes): default of ContainerWriteOptions.maxBytes,
  ContainerLimits.maxArchiveBytes, ImportLimits.maxArchiveBytes and ImportLimits.maxTotalBytes.
- Unchanged: ImportLimits.maxSnapshotBytes (4 GiB - 1), maxAssetBytes (1 GiB), maxEntries (256), maxNameBytes (240),
  maxManifestBytes (1 MiB), maxRatio (100); ContainerWriteOptions.zip64Threshold (4 GiB - 1, tests only).
- **ZIP64 extra rule**: central record: if an extra field 0x0001 is present, its data length = 8 x (number of the three
  fields uncompressed size, compressed size, local header offset that equal 0xFFFFFFFF); a marked field without the
  extra is refused as before. Local header: the same with the two size fields. Violation: ws.archive.format "an entry's
  32-bit fields do not match its ZIP64 record".
