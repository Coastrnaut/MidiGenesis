# Research: MG-3851

Source: RFC 1951 (DEFLATE Compressed Data Format Specification version 1.3, P. Deutsch, 1996) and PKWARE APPNOTE
section 4.4.5 (method 8). Both are already the basis of the container (APPNOTE); no file is downloaded.

- Decision: writer uses fixed-Huffman blocks only, LZ77 with a 32 KiB window, a hash of 3 bytes and chains bounded at
  64 steps, minimum match 3, maximum 258; one block per 64 KiB of input. Rationale: fixed Huffman needs no code-length
  tables, so the writer is small and easy to read; DEFLATE readers must accept it. Alternative: dynamic Huffman in the
  writer (better ratio, about 200 more lines) - later improvement.
- Decision: the inflater implements all three block types with canonical Huffman decoding by code-length counts
  (RFC 1951 3.2.2), the code-length alphabet order 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15, and the length and
  distance base tables of 3.2.5. Refusals: reserved block type 3; stored LEN != ~NLEN; incomplete or over-subscribed
  code set (except the single-code distance case RFC allows); repeat code 16 with no previous length; code lengths past
  the declared count; literal/length symbols 286-287 or distance symbols 30-31; distance beyond output; end of input;
  output past the declared size; trailing bytes after the final block are ignored only if they are padding zero bits of
  the last byte.
- Decision: hand-written vectors are built in the test by a small bit writer (LSB-first) from the RFC rules, so each
  vector's bytes are derived visibly: a stored block "abc", a fixed block with literals and one back reference, a dynamic
  block with explicit code lengths, a mixed three-block stream.
- Decision: per-entry in-memory compression, entries up to 256 MiB (bounded memory); larger ones stay stored. The
  writer computes CRC over the uncompressed bytes (unchanged) and writes method 8, version needed 20.
- Decision: the ratio limit stays 100 for import; the writer stores an entry whose ratio would exceed 100.

## Results (2026-12-21, slot 1, Release Ninja build)

- core.archive_deflate_vectors: pass. Hand-written stored, fixed (literals, back reference, overlapping copy, length
  258) and dynamic blocks and a mixed three-block stream decode; the fixed vector for "abc" (4B 4C 4A 06 00) is worked
  out by hand and rebuilt by the test's bit writer. Writer round trips of 6 inputs; 3,145,763 text bytes became 69,123.
- core.archive_deflate_planted: pass. 8 damaged streams refused with ws.archive.deflate (reserved block type, stored
  length check, distance too far back, bad code lengths, stream ends early, more / less data than declared, trailing
  bytes); compressed container entries read back (300,003 bytes stored as 6,124), an incompressible entry stays
  stored, a damaged compressed entry is refused and leaves no file; the default container bytes are unchanged.
- test_workspace_archive_compact: pass. 200 versions on two branches: snapshot database 1,052,672 bytes, stored archive
  1,254,457 bytes, compact archive 127,342 bytes (database entry 102,108, ratio about 10). The import has identical
  version ids, envelope and score hashes, history digest, branches, blob digest and workspace id. A damaged compact
  archive is refused (ws.archive.deflate) and creates nothing.
- cli.ws_export_compact: pass. CMake's own archive reader (an independent DEFLATE reader) extracts every entry of a
  compact archive and each matches the manifest's SHA-256; the archive restores; `--compact` with `.mid` exits 2.
- core.workspace_archive_import_standalone: its case for a refused compression method now uses bzip2 (method 12)
  because DEFLATE is imported (named change to an existing test).
- Convergence note (T016): the writer emits one final fixed-Huffman block for the whole entry, not one block per
  64 KiB as first planned. Fixed-Huffman blocks have no size limit in RFC 1951, the output is the same on every run,
  and readers (the in-house inflater and CMake's) decode it; splitting would add code without a size gain.
