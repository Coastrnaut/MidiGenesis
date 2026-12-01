# Research: MG-354 Archive import

Sources (read-only page fetches on 2026-12-01; paraphrased). New: S772, S773. Reused: S771 (ZIP format, MG-353).

- **S771** PKWARE APPNOTE 6.3.10, 4.4.2 (host byte 3 = UNIX, attributes depend on the host), 4.4.4 (bits 0, 3, 11),
  4.4.5 (method 0), 4.4.17.1 (names relative, forward slashes, no drive letter or leading slash).
- **S772** Microsoft Learn, "Naming Files, Paths, and Namespaces", section "Naming Conventions" and "Fully Qualified vs.
  Relative Paths": reserved characters (`< > : " / \ | ? *`), control characters 1-31, reserved device names CON, PRN,
  AUX, NUL, COM1-9, LPT1-9 (also with an extension and with superscript digits), names must not end with a space or a
  period, `.` and `..` components, drive-relative forms such as `C:tmp.txt`; do not assume case sensitivity.
- **S773** D. Fifield, "A better zip bomb", USENIX WOOT 2019 (abstract): overlapping files in the container give a
  non-recursive bomb whose output grows quadratically (over 28 million : 1 at the format limits).

## Decisions

- **Decision**: refuse overlapping entries in the directory reader (S773) and refuse any declared ratio above 1:1 for
  stored data and above 100:1 for anything; deflate is refused anyway (MG-353 subset).
- **Decision**: name rules from S772 plus S771 4.4.17.1: no backslash, colon, control characters, leading slash, empty,
  `.`/`..` components, trailing dot/space, device names (with or without extension); duplicates compared ignoring ASCII
  case (S772 "do not assume case sensitivity").
- **Decision**: links and special files refused from the UNIX attribute type (S771 4.4.2/4.4.15); DOS directory
  attribute and trailing-slash names refused as folder entries.
- **Decision**: validate everything from the directory before reading any data except the bounded manifest; extract only
  into a new staging folder; reuse MG-349 restore for the workspace itself. **Alternative**: extract then validate
  (rejected: writes hostile data to disk first).
