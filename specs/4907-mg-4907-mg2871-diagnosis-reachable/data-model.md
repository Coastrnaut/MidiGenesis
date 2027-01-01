# Data model: MG-4907

**New keys on a `result` line** (all optional for a reader): `visible_chars` (int), `tools_offered` (int), `reasoning_reported`
(bool), `notes_parsed` (int, absent = the form has no note entries), `candidates` (int, absent = no such list), `diagnosis` (object).

**ReplyRow**: `run`, `song` (0 = a research run), `attempt`, `id`, `lineage`, `diagnosis`.

**RunReplies**: `rows`; `withoutEnd` (one entry per request without a known end: song, attempt, id, role, code); `neverSent`, `unreadableLines`; `mock`; `planFailed`; `songsNotSent`; `songs` (1 for a research run).

**Diagnosis object**: MG-2871's keys. `status`, `recoverable_notes` and `recovered_notes` may be `unknown`; token counts may be `not reported`.

**Counts**: each row counts once in `replies`; distinct `lineage` values are the requests; a run with a failed plan counts in `no_candidate`
and its rows stay in the list of replies but not under its roles.
