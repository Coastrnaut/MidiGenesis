# B2 zero-send record (MG-1079 amendment 003, T020)

Run 2026-12-11 14:20 EST on branch feat/mg-1079-1134-s2 (slot-1), Release build
`build/windows-msvc-ninja/Release/mg_budget_journal_check.exe --zero-send-fixture <scratch journal>`, exit code 0.

Output (the scratch path shortened to `<tmp>`):

```
zero-send fixture: journal <tmp>/zs.journal, reserve/dispatch/settle not_sent ok, held 0, sends 0
```

What it shows: one request reserved, dispatched and settled as `not_sent` leaves nothing held, and the fixture makes no
send. The journal half of B2 is recorded here. The validation-tool half (a real_validation dry run through the journal)
stays open, as research R8 allows, until MG-1127's transport spy lands (slot-2). No provider was contacted and no key
was read.
