# Data model: MG-4036

- **Material** (`mg::ai::sendrights::Material`): `origin` ("" own; `smf-import`, `song-text-import` or another
  non-empty `source` value), `scoreHash` (canonical event hash), `songKey` (`song:<workspace id>` or
  `score:<scoreHash>`). `imported()` = origin non-empty.
- **SongGrant** (in the book): `songKey`, `origin`, `statementVersion` (`send-rights-v1`), `route`, `at`.
  Covers a material only when songKey, origin and statement all match.
- **RightsBook**: process-wide, thread-safe set of SongGrants for this run; `grant`, `covers`, `clear` (tests).
- **StructuredRequest.material**: `std::optional<Material>`; absent = a declared way that sends no opened song. Never
  serialised, shown or hashed.
- **Confirmation line** `mg.send_rights/1` (song form): `schema`, `origin`, `score_hash`, `song_key`, `statement`,
  `route`, `at`. MG-3449's request form (with `request_sha256`) is unchanged.
