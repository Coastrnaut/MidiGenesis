# Data Model

Child candidate (an existing kept-candidate record, written by keepEdit):
- `details.parentIds` = [parent id]; `details.tool` = `person.edit`; `details.toolVersion` = 1;
  `details.parameters` = {`surface`: `studio` | `command line`}; base version and scope = the parent's.
- Refusals (nothing kept): the store's codes, e.g. `candidate.unknown`, `candidate.unchanged`, the scope and lock codes of
  the scoped check, `ws.service.read_only`.

Window state (in memory): parent id, the copy document's notes, the last kept child id, a status line.
