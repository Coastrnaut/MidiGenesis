# Who still reads the spec folders? (RP-327) And are the human-only checks named as not observed? (RP-690)

Reading only. Nothing was deleted, moved, built or run from the product.

## The pilot rule, written and committed before the readers of any single folder were looked at

1. Start with the features on `origin/main` whose engineering ledger state is `pass` and whose `spec_path` folder exists there.
2. Drop a feature when its ledger entry has a blocker, or its `real_validation` state is something other than
   `not_applicable` or `pass`, or its notes, divergence or next action say parked, blocked, open, pending or unresolved.
3. Drop a folder when any file in it is pinned by a hash: a SHA-256, SHA-1 or Git blob id of one of its files (with
   either line ending) stands in any file outside `specs/` on either branch; or a line that names the folder has a
   40 to 64 digit hash within three lines of it (the engineering ledger is left out of this second test, because every
   entry there has log hashes); or a frozen or registered record names the folder (file name contains `frozen`,
   `preregistration`, `registration`, `registry`, `experiments-r6`, `claim-table-rules`, `decision-rules`, `deviation`,
   `protected`).
4. Sort what is left by MG number and cut it into five equal parts. In each part take the two folders with the smallest
   SHA-256 of the text `R49:` plus the folder name.
