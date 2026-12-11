# Research: MG-1001

- R1 Save path: every writer calls `saveLedger` (ledger.cpp:151; 8 call sites). Decision: the refusal lives there, so
  every writer gets it. Load hashes are remembered per path in loadLedger.
- R2 Expected hash transport: environment variable (MG_LEDGER_* family already used for tests and paths). Rejected: a
  global CLI option (main.cpp parses options per command; ten commands would change).
- R3 Successor/retirement: optional fields; absent fields change no output, so the 1095 existing records and every
  expected-output case set stay byte-identical. Rejected: notes parsing (free text, not typed).
- R5 Soft ordering edges (FR-016): the live ledger has MG-1043 soft-after MG-1078 while MG-1078 lists MG-1043 as a
  predecessor. Decision: a soft edge that would close a cycle is not enforced (and not an error); the plan contradiction
  goes to the lead as an open question. Alternatives: refuse (live ledger fails validate; rejected) or edit the plan
  entry (not this feature's file; rejected).
- R4 Later-id ordering: the plan entry scope is copied into the ledger record by `extend`, so the text is already
  there (17 records). Rejected: a new field (would need a rewrite of 102 allocated records, a ledger edit outside
  bind/record).
- R5 Round 6 row note: rendered only when round6 exists and round7 does not, so older fixture expectations without a
  round6 block are unchanged; the live report changes by one line (regenerated in the same change).
- R6 Round8 split: auditLedger already reads round8.baseline_count (round6_migration.cpp:1120-1131); the assertion goes
  next to it, using 993 (the last Round 7 id, MG-993) and round8.first_id.
- R7 Helpers: round.cpp isMgId (3 digits only), commands.cpp fnum (any digits), mgIdAtLeast3 (3+ digits): all become
  mgid::number/isCanonical. Canonical ids behave as before; only malformed spellings change (never valid ledger ids).
