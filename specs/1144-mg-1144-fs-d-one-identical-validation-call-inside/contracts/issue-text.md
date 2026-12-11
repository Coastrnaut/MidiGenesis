# Contract: shared issue text (D1)

- Line: `<code> <path>: <message>` (one space after code, `: ` after path), UTF-8, no trailing newline per line.
- Unparsable draft: exactly `ingest.json: the draft is not valid JSON`.
- Order: stable sort by code, then path, then message, comparing bytes; applied after the validator returns.
- Cut: first 20 lines; the full count is recorded only in `result.json` (`fsd.windows[].issues_total`), never told to
  the model.
- Users: the route's per-draft check, the P+ feedback turn and `window_check_draft`; no other producer.
- Format hash: lower-case hex SHA-256 of the lines produced for the built-in canonical issue set, joined with `\n`.
  The expected value is frozen in `fullsong.fsd_same_call_both_arms`; any change is a new MG id (spec Assumptions).
- P+ feedback turn: `The draft was checked and has these issues: <issue lines>. Fix them and answer again.` with
  `<issue lines>` = the lines joined with `\n`.
