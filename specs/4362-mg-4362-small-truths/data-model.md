# Data model: MG-4362

- Critique record of a role critic: `spoke` (bool: an answer came back), `used` (bool: it is in the record), `why_not` (text, empty when used). Absent in old records and for the
  independent critic. In list and show: `role_answer`: `used` | `not used: <why>` | `did not speak: <why>` | `not known`.
- Audit record: unchanged.
- Factory event line: unchanged.
- `LockInTheWay` (in memory only): `why` (text, empty: nothing in the way), `readable` (false: the stored region locks can't be read).
