# Data model: MG-4036

- **Origin** (`source` in the song): no field = the person's own; `smf-import`, `musicxml-import`, `song-text-import` or
  another value = imported; an empty or unreadable value = imported with the origin `unknown`. A song built from another one
  keeps the origin of the song whose notes it keeps, unless it has its own (FR-015).
- **Material** (`mg::ai::sendrights::Material`): `origin` ("" own, else as above), `scoreHash` (canonical event hash),
  `songKey` (`song:<workspace id>` or `score:<scoreHash>`), `importMark` (32 random hex characters of one import in the
  studio window; empty in another process). `imported()` = origin non-empty.
- **SongGrant** (in the book): `songKey`, `origin`, `statementVersion` (`send-rights-v1`), `route`, `at`, `importMark`,
  `scoreHash`. Covers a material only when songKey, origin and statement all match and, for a material with an import mark,
  the mark matches too; for a material without one, only when the grant has none either and the score hash is the same. The
  route is recorded, not compared: one Yes covers every AI of the run.
- **RightsBook**: process-wide, thread-safe set of SongGrants for this run; `grant`, `covers`, `clear` (tests).
- **StructuredRequest.material**: `std::optional<Material>`; absent = a declared way that sends no opened song. Never
  serialised, shown or hashed.
- **Confirmation line** `mg.send_rights/1` (song form): `schema`, `origin`, `score_hash`, `song_key`, `statement`,
  `route`, `at`, and `import_mark` when the material has one. MG-3449's request form (with `request_sha256`) is unchanged.
