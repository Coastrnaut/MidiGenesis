# Research: MG-1616 ZIP64 slice

- Decision: PKWARE APPNOTE 6.3.x ZIP64: extra field id 0x0001 (sizes then offset, 8 bytes each, present only for fields
  set to 0xFFFFFFFF), ZIP64 end record 0x06064b50 (56 bytes, no extensible data), locator 0x07064b50 (20 bytes), version
  needed 45. Rationale: the only large-file form every ZIP tool reads. Alternative: split archives (multi-part; refused by
  the reader today and awkward to carry).
- Decision: large form only when needed. Rationale: FR-002 byte identity; existing archive hashes in fixtures stay.
- Decision: real large test builds a 4.2 GiB archive from two 2.1 GiB entries of one source file, so the second entry's
  position and the directory position pass 4 GiB, with about 6.3 GiB of temporary disk; entry sizes over 4 GiB are
  covered by the planted threshold. Alternative: one 4.1 GiB entry (8.2 GiB disk).
- Decision: compression, encryption, compact history and import-limit raise go to the proposed split (spec "Scope").
