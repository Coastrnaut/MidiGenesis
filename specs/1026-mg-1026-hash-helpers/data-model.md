# Data model: MG-1026

| Helper | Input | Output | Failure |
|---|---|---|---|
| sha256Hex | bytes | 64 lowercase hex | none |
| sha256File | path | (hex, bytes read) | `io.read` (missing, folder, open, read) |
| sha256HexLf | text | hex of text with CR-before-LF dropped | none |
| crc32Update / crc32 | crc (starts 0), bytes | uint32 | none |
| fnv1a64Update / fnv1a64 | state or basis, bytes | uint64 | none |

Constants: kMgFnvBasis 1469598103934665603, kStdFnvBasis 14695981039346656037, kFnvPrime 1099511628211.

Exception list line: `<product file> <oracle path> <reason>`; comment lines start with `#`.

Guard report line: `oracle contamination: <file>: <kind> <oracle path>` with kind `build` or `include`; final line
`r8_oracle_contamination: OK files=<n> exceptions=<k>`.
