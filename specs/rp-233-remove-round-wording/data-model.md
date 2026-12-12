# Data model

- **Live line**: (file, line number, terms) counted by the emulation after allow-list blanking.
- **Changed line**: (file, line, before, after); invariant: the multiset of ids, paths, backtick spans and quoted
  strings in `before` equals that in `after`, line count unchanged.
- **Rename row** (RP-234): path, proposed purpose name, reader count, readers by area, movable yes/no, reason.
- **History-area row** (RP-237): path, kind of record, movable yes/no, reason (registration, frozen.json-named,
  hash-pinned, folder allow-listed).
- **Item status** (status.md): item id, proposed status (pass / partial / pending / draft), reason, evidence.
