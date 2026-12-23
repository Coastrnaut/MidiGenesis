# Data model: mg.album.bible_guard/1

- Finding: check (key | motif | register | name | repair), track (track id), item (key text, motif name, part name), message.
- Guard result: schema, outcome (passed | repaired | failed_after_repair), repair_turns (0 or 1), first_findings,
  findings (final), statement.
- Read-only check (command): schema, outcome (passed | findings), repair_turns 0, findings, statement.
