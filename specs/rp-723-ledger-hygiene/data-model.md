# Data model

- **Ledger item (v1)**: keys as found in the ledger; the schema document is the full list. Status words in use:
  pending, in_progress, done, superseded.
- **Finding triple**: [aliases, locators, claim]; aliases and locators split by "|" and aligned by position.
- **Engineering ask**: item, what, where, acceptance (with a planted failing input).
- **Proposed status row**: item, proposed status, what is left, evidence files.
- **Finding map row**: item, finding number, alias, where it is answered (file and section, or ask, or proposal).
- **Spot-check row**: record, rule numbers checked, result (pass or fail), note.
