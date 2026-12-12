# Contract: tests/governance/r8/mg965_wording_note.cmake

Inputs: `-DNOTE=<note file> -DLEDGER=<ledger json> -DID=MG-965 -DWORK=<scratch dir>`.
Output lines: `MISSING <F1..F4> in <note|ledger>` for the real inputs; `PLANTED <name>: rejected (<finding>)` per
planted case; last line `mg965 wording note: OK (4 facts, <n> planted rejected)` on success, otherwise
`mg965 wording note: FAILED` with FATAL_ERROR. Planted cases: `ledger-reverted` (the record's notes without any note
holding F1..F4), `note-no-F1` .. `note-no-F4` (the note with one phrase removed).
