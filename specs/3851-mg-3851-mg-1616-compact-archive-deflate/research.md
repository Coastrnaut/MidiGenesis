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
