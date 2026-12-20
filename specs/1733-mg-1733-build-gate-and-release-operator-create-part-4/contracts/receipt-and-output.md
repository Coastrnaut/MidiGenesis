# Contract: check output and receipt (MG-1733)

Check output lines (unchanged form, new kind):
- `PIN <cell>~smf <hash> ok` | `FAIL PIN <cell>~smf <hash> MISMATCH (pin <pin>)` | `FAIL PIN <cell>~smf <hash> has no pin`
- planted: `planted <cell>: caught (notes differ, identity matches, smf differs)`; otherwise a `FAIL planted` line
- pass: `r7_note_identity_check: OK (20 cells, 60 pins, planted change caught)`
- exit 0 OK, 1 failed check, 2 usage/unreadable fixture/unwritable receipt

Receipt (MG-2769 format): rows of kind `smf` are added; the comparator accepts kinds `notes`, `identity`, `smf` and
prints `note identity: same (<n> platforms, 60 of 60 hashes, commit <sha>)` or `DIFF <cell> smf: <a> / <b>`.
