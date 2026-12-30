# Contract: system files in a bundle folder

| Entry | Counts as |
|---|---|
| `.DS_Store`, `Thumbs.db`, `desktop.ini` at any depth | the system's (MG-4876) |
| regular file `DIR/._NAME`, first four bytes 00 05 16 07, and `DIR/NAME` is `manifest.json` or a key of `files` in the manifest | the system's |
| any other `._` entry: no such file in the list, beside a folder, a folder, a link, another content, unreadable | the person's |

Unchanged: code `bundle.other_files`, its message, and what is refused before, during and after the exchange.
