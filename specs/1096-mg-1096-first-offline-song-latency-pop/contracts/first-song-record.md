# Contract: first-song record and test names

Tests (CTest names are product-facing):
- `ux.first_offline_song`: positive journey; writes the journey part of the record; passes only on the data-model
  pass rule.
- `ux.first_offline_song_negative`: same journey with one planted outbound call; passes only when the journey
  verdict is `failed` and the reason names the step.
- `ux.first_offline_song_record`: reads planted records (stale human SHA, timed != untimed, missing reason on
  not_measured, an `achieved` field) and requires each to be refused.

Timing mode (manual, measurement host only): `mg_studio_tests first_offline_song --timing --release <file>`; without
a matching release it writes `timing.status = not_measured` and exits 0 having started no timed work.

Consumer: MG-1097 reads `journey.status`, `timing.status`/`summary`, `human_task.status` for its offline first-song
and speed rows; any other value than `passed`/`measured`/`observed` is shown as is, never upgraded.
