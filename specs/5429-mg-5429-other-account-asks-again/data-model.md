# Data model

- **ShownAccount** (memory): `name`; `mark` = 32 hex digits of salt, ":", SHA-256 over salt, name and key, each with its length. Empty mark: the
  account can't be determined and equals none, not even another empty one.
- **Approval of a plan**, field `asks.account` (optional text): the mark. Absent in older approvals and when the AI has no Claude account.
- **Record of a run** (`resume` draft), field `account` (optional text): the mark of the account the run last went on with. Absent as above.

Neither field holds a name or a key. A reader of an earlier version ignores both.
