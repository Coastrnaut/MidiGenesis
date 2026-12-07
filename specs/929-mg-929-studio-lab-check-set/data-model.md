# Data Model: MG-929

- **Recorded list** (input): `{"stratum"?: string (default "main"), "results": [{"song": string, "seed": integer,
  "file": string (relative to the list), "status"?: "ok"|"excluded"|"refused"}]}`. Entries apply in list order; a
  non-ok status ends that song (E43 `break`), later entries of the song are ignored.
- **Song record** (internal): status, raw {construct: {metric: {level: [values per seed]}}} (controls appended per seed
  and level), hashes {construct: {seed: {level: sha}}}, eligible {construct}, planted {construct: {level: {seed}}},
  dropped [construct with a non-ok piece].
- **Level manifest**: `midigenesis.r6.construct_levels.v1` {seeds [strings], levels 6, entries [{song_id, construct,
  eligible, planted [[per seed] per level], outputs_sha256}]}; outputs_sha256 = sha256 of "hash\n" over levels then
  seeds ("None" when missing).
- **Check result**: kind, outcome (`matches`|`differs`|`level_set_mismatch`|`manifest_not_frozen`), matches,
  expected_sha256, actual_sha256, regenerated_sha256, compared, differing (null when not compared),
  differing_entries (<= 20), reason (when not compared or nothing regenerated).
- **Summary result**: stratum, songs (song rows), metrics (metric rows), controls, verdicts {holds, fails,
  undetermined, not_estimable}, void [names], outcome (`summarised`|`void`), min_clusters, threshold.
