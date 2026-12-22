# Data model: MG-2356

- `PrivacySummaryInput.importedMaterial` (bool, default false): the song is imported material (MG-3449).
- `PrivacyStatement{id="send_rights", sent=false}`: present only when importedMaterial and the provider sends; placed
  directly after `score_context`.
- Staleness result: `std::vector<std::string>` of line ids (in the rebuilt notice's order, then extra ids of the shown
  notice), plus `retention_facts`; empty = current.
- Disclosure gap: `std::vector<std::string>` of MG-2480 field names (`tempo`, `metre`, `key`, `title`, `sections`, `chords`,
  `track_summaries`) sent but not named.
