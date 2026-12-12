# Data model: MG-1012

## ReleaseManifest
- header: `release_manifest qt <version|none|unknown> (sha256  size  path, sorted)`
- entries: list of Entry, sorted by path bytes, unique paths, at least 1

## Entry
- sha256: 64 lower-case hex; size: decimal bytes; path: relative, "/" separators, no leading "/", no ".."

## RecordedManifest
- either a ReleaseManifest or the bin-root form (first line starts with `bin_root `); entries as above

## CompareResult
- EQUAL | lines `DIFF <path>`, `ONLY_A <path>`, `ONLY_B <path>`, `HEADER a=<..> b=<..>`

## ScanFinding
- `LEAK <path> <utf-8|utf-16le> <root>`
