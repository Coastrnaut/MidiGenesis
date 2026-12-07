# Research: MG-910

## D1 Zip bytes equal to Python's zipfile

- **Decision**: Write the archive by hand: per entry a local header (signature, version needed 20, flags 0x0800 when
  the name is not ASCII else 0, method 0, DOS time 0x0000, date 0x0021 for 1980-01-01, CRC-32, sizes, name length,
  extra length 0, name, data), then the central directory (version made by 0x0314 = 20 and Unix, version needed 20,
  the same flags, method, time, date, CRC, sizes, name length, extra 0, comment 0, disk 0, internal 0, external
  0x81A40000, local offset, name), then the end record (comment length 0). Entries in UTF-8 byte order of names.
- **Rationale**: These are the bytes CPython 3.12 `zipfile` writes for `ZipInfo(date_time=(1980,1,1,0,0,0))`,
  `create_system=3`, `external_attr=0o100644<<16`, `ZIP_STORED` into a BytesIO (checked on a two-entry sample with an
  ASCII and a non-ASCII name: 199 bytes, no data descriptor, no extra field).
- **Alternatives**: a zip library (different headers, new dependency).
- **Limit**: an entry or offset at or above 0xFFFFFFFF or 65535 entries would need zip64: refused, exit 3
  `evidence.io.zip64` (Clarifications).

## D2 Zip reader for verify, compare and lineage

- **Decision**: Read the end record, then the central directory; for each entry read its local header and data
  (stored entries only; a compressed entry, a bad signature or a truncated file is "not a zip", exit 3 as Python's
  BadZipFile path). Names in central-directory order (Python `namelist()`), duplicates keep the last for `read`.
- **Rationale**: bundles are only ever written by the pipeline (stored); verify's planted damage edits bytes inside a
  stored entry or the manifest.

## D3 Volatile strings on code points

- **Decision**: Decode UTF-8 to code points and hand-scan the ISO time and absolute-path patterns of evidence.py
  (ISO `\d{4}-\d\d-\d\dT\d\d:\d\d(:\d\d)?(\.\d+)?(Z|[+-]\d\d:?\d\d)` with Unicode digits as Python's `\d`; ABS
  `(\b[A-Za-z]:[\\/]|\\\\[^\\\s])[^\s"'<>|*?]*` with Python's Unicode `\s` and `\b`), then `re.match(r"/[A-Za-z]")`.
  Substitution order as Python: ISO first, then ABS on the result.
- **Rationale**: std::regex works on bytes (and its `\s`/`\d`/`\b` are ASCII), which would split non-ASCII text
  differently. The scanner uses Python's `str.isspace`, `str.isdigit`-for-`\d` (Unicode category Nd) and `\w` tables
  for the code points that occur; the test plants NBSP, an ideographic space and Arabic-Indic digits.
- **Alternatives**: std::regex with ASCII classes (differs on non-ASCII input).

## D4 JSON forms

- **Decision**: bundle-manifest.json and environment.json use G1's `pretty` (Python `dumps`: indent 2, sort_keys,
  ASCII). Canonical `.json` content, lineage records and the compare report use a new additive form `pretty-unicode`
  (indent 2, sort_keys, `ensure_ascii=False`); `.jsonl` content uses `compact`; roots hash the `compact` form of the
  rows (`canon_json`).
- **Rationale**: matches each Python call site; the float repr and escaping stay in one writer.

## D5 Float rounding to 12 significant digits

- **Decision**: `strtod(snprintf("%.12g", v))`, then the usual repr.
- **Rationale**: Python's `format(v, ".12g")` and the UCRT/glibc `printf` are both correctly rounded, so the
  intermediate decimal and the reparsed double are the same.

## D6 Python key order versus mg::Json

- **Decision**: rely on sorted output: every Python write here uses `sort_keys=True`, and `strip_volatile` keeps key
  sets only. Where Python iterates a dict in insertion order to build a list (lineage `facts`, `exes`, environment
  `whole`/`raw_kept` in file order), the C++ code iterates in the same source order (file list in UTF-8 order, sorted
  configurations and programs as Python sorts them).

## D7 Oracle and planting

- **Decision**: tests/evidence/bundle/oracle.py and tests/evidence/lineage/oracle.py (`python -I`, under 80 lines
  each) import evidence.py, patch `platform.node` to the value of COMPUTERNAME/HOSTNAME and
  `platform.python_version` to None (bundle only), call `bundle`, `verify`, `compare_bundles` with the report writer of
  `cleanroom_main`, `lineage_write`, `lineage_check`, `lineage_query`, and print the result in canonical JSON or
  `error <exit> <message>`. The CMake scripts plant the inputs (D/S/P only) and compare bytes.
