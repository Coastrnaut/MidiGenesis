# Contract: core.r6_mt_song (MG-2683)

Command: `mg_core_tests r6_mt_song_check <pairs.json> <verdicts.json> [--write]`

- Reads the pairs (data-model.md). An invalid pair file or a pair whose key B is not key A moved by `shift`: prints
  `FAIL pairs.<code>` and exits 1.
- Composes both songs of each pair with the song engine's defaults and the pair's key; a compose error fails the run.
- Prints one line per verdict row, then `exemption <component> ...` lines, then either `written <path>` (`--write`) or the
  comparison with the record.
- Check mode exits 0 and prints `r6_mt_song_check: OK (<n> verdicts, ...)` only when: the computed table equals the record;
  the row count equals the expected count; the audit finds no unexplained failure, stale or unknown exemption or bound
  violation; every guitar row holds; and every planted fault is refused:
  1. a pitch moved by the wrong amount, 2. a moved onset, 3. a drum note moved with the key, 4. a guitar note at 77 in
  key B, 5. a missing track row, 6. an exemption on a holding row.
- Write mode skips the planted faults and the record comparison and rewrites the record.
