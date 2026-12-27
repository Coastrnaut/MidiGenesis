# Contract: `midigenesis_ws import --journal` with a journal that holds no complete snapshot (MG-4054)

Adds to the MG-333 import contract (specs/333-mg-333-legacy-import, not edited).

- With a SOURCE: the import goes on with the source alone and ends 0. The report holds one warning:
  `<journal file name>: the journal holds no complete snapshot; only the project was imported`
  (text: a `warning:` line; `--json`: an entry of `warnings`, `recovered` is null). No `recovered-journal` branch is made.
- Without a SOURCE: refused with `ws.import.journal`, exit 5; the target folder is not left behind.
- A journal file that cannot be read refuses the import as before, with or without a SOURCE.
