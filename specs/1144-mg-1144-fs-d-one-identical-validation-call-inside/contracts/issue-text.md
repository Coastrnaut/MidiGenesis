# Contract: shared issue text (D1)

- Line: `<code> <path>: <message>` (one space after code, `: ` after path), then ` (<place>)` when the issue is about one
  entry of the draft (FR-014); UTF-8, no trailing newline per line.
- Place: `<entry>[: [section <s>, ][track <name>, ]bar <b> beat <n>[ tick <t>]]`. Entry: `added note <i>`, `removed note <i>`,
  `changed note <i>` or `finding <i>`, i from 1. Section as in the window request (from 0). The place of an added note is its
  start; of a removed or changed note, where it is in the song now. Unknown parts are left out. Issues about the whole
  draft, a lock key or the footprint have no place.
- What the model sees: the privacy layer turns `<path>: ` into `[path] ` and the track name into its alias, in every arm.
- Unparsable draft: exactly `ingest.json: the draft is not valid JSON`.
- Order: stable sort by code, then path, then message, comparing bytes; applied after the validator returns.
- Cut: first 20 lines; the full count is recorded only in `result.json` (`fsd.windows[].issues_total`), never told to
  the model.
- Users: the route's per-draft check, the P+ feedback turn and `window_check_draft`; no other producer.
- Format hash: lower-case hex SHA-256 of the lines produced for the built-in canonical issue set, song and draft, joined
  with `\n`: 87532f2e9ff149623ebb878f73dd3fae1551c0748589a15f4e4200c1ac359ae4. It is frozen in `fullsong.fsd_formatter` and
  `core.full_song_standalone`; after the first recorded pass any change is a new MG id (spec Assumptions).
- P+ feedback turn: `The draft was checked and has these issues: <issue lines>. Fix them and answer again.` with
  `<issue lines>` = the lines joined with `\n`.
