# Status: RP-191 floor and funding-trigger record

Date: 2026-12-10 (EST). Worktree research/paper at 28f76ee28. Deliverable:
`docs/lab/research-review-audit/study400-floor-trigger-record.md` (new, uncommitted; the research lead commits).
Outcome-blind: no run output, cells file, MidiGenesis-out folder or rulings-2026-12-10.md read; no holdout path opened.

## Checks (quickstart.md)

1. Literals: 16 of 16 quoted lines (12 first-block, L2, L3, L6, superseded 17:50 X exposure) match a whole line of b136
   at 6ea69dd64 or (superseded line) 69413b63d, by `grep -x -F` after CR removal. 0 mismatches.
2. Floor: the record's §1 block is copied from `git show 844e3741f:docs/lab/engineering/steer.md` lines 114-118.
3. Blobs: 6 of 6 trigger files have blob at sealing commit = blob at HEAD = `git hash-object` of the worktree file;
   each has 1 commit. Values in the record §3. Rule sha256 2473eaf4...1851 equals amendment 001's stated value.
4. Receipt search at writing (~19:00 EST): `git log --all -i --grep="F0b-4"` lists only f01520f51 (design v6.1, not a
   receipt); `git ls-files` has no F0b-4/F0b4 file (holdout paths excluded). 0 receipts.
5. Disposition: exactly one line "Disposition of amendment 003: owner-approved".

## Open

- T010: the research lead repeats check 4 just before committing and appends the result here:
  `committer re-check: <date time EST> <result>`.
- Owner words on superseding T1-T6 for the GEN vs P+ study (record §6) do not exist; not filled in.

## T010 (committer, 2026-12-10 18:40 EST)

`git log --all -i --grep="F0b-4"` before commit:

```
f01520f51 b105: design v6.1 resolving b110 (23 findings: 19 resolved, 3 owner-owed, 1 F0b-4-owed): fees in S, kappa over all priced classes, overspend bound, G2 3+/8, G3 terminal stops, C-choice rule, objective PASS
```

No F0b-4 receipt commit exists at this time.
