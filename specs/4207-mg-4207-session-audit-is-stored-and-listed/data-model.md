# Data Model: MG-4207 (no new tables)

- Recorded exchange: MG-490 `provider_audit` row; session label = the studio session label (spendPeriod), role
  `composer_session` or `ai_song_flow`; `result_hash` + `revision` set by FR-010 (once, never relinked).
- Kept transcript: MG-491 row for one audit seq: request = kept request text; response = kept answer text; scheme of
  the platform cipher; expiry = created + retention days.
- Transcript setting: MG-491 settings row (enabled, retention 1..365); default off.
