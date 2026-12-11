# Data model: RP-191 record layout

## Owner literal (one row each)
- id (F0 floor, H1-1..H1-12, H1-X-restated, L2, L3, L6, L6-confirm, H1-X-superseded)
- verbatim text (copied byte for byte from the source)
- EST time; relay route; source file and commit; first-appearance commit
- status: in force | superseded (by which id)
Validation: text equals the source line; every b136 literal line appears exactly once.

## Sealed trigger file (one row each, 6 rows)
- path; role (rule, 001, 002, 003 draft, 003, 004); owner words or "research ruling"
- sealing commit and EST time; blob at sealing; blob at HEAD; blob in worktree; sha256 (HEAD blob); commits touching it
Validation: the three blob ids are equal; commits = 1.

## Disposition (amendment 003)
- value: owner-approved | rejected | superseded by decision 1 (exactly one)
- source: commit + owner words; related correction (004)

## Receipt check
- search commands; result at writing; committer's repeat result (status.md)
