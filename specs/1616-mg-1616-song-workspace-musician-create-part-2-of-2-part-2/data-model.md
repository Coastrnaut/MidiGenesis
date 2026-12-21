# Data model: MG-1616 ZIP64 slice

- Entry in the large form: local header sizes 0xFFFFFFFF + extra 0x0001 {uncompressed u64, compressed u64}; central
  sizes and offset 0xFFFFFFFF + extra 0x0001 {uncompressed, compressed, offset}; version needed 45 (local and central).
- Archive end in the large form: ZIP64 end record {size 44, made by 45, needed 45, disk 0, cd disk 0, count, count,
  cd size u64, cd offset u64}, locator {disk 0, end-record offset u64, disks 1}, classic end with counts 0xFFFF and
  size/offset 0xFFFFFFFF.
- Validation: the locator sits right before the classic end; the end record sits right before the locator; directory
  offset + size equals the end-record offset; a 0xFFFFFFFF field without its extra value is refused; local and central
  resolved sizes must agree (`localMatchesCentral`).
