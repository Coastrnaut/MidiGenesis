# Contract: studio export preview (MG-3337)

`studio export preview --format mid|musicxml [--input SONG | --project P --branch B] [--json]`

- Exit 0: the reply follows data-model.md.
  - outcome is `clean` exactly when items is empty;
  - counts add up to the number of items.
- Exit 2:
  - studio.usage.format, for a missing format or a format other than mid or musicxml;
  - the usual input usage errors.
- Exit 3 and 4: input unreadable or unparseable, as for smf risks.
- Exit 6: the score writer fails (musicxml only).
- Writes no file and makes no network call.
- Text line: `bar B beat N, part P "name" voice V: <kind> <detail>`. Scope `score` lines start with `score:`, and scope
  `track` lines start with `part P:`.
