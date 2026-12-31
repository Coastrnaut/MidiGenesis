# Contract: backup, restore, edit one copy, library list (MG-3116)

1. Song S in root A with 3 versions. `backup S` -> backup under S/backups. `restore <backup> --into B/R`.
2. `info --json` of S and R: same id.
3. One commit on main and one second branch in the edited copy (S in ac01, R in ac02): 4 versions and 2 branches there,
   3 versions and 1 branch in the other (the second branch: research, 2026-12-25).
4. `library rebuild --index F --root A --root B`; `library list --index F` and `--json`.
5. Expect: one entry, state `ambiguous`, otherPaths = {S, R}; text lines `copy: <S>  versions n, branches b` and
   likewise for R; JSON `locations[]` with the same numbers; numbers equal each folder's own history/info.
6. Planted, twice: JSON locations rewritten to the newest copy's numbers, and to its branch count only with the versions
   right -> each comparison reports unequal.

| Test | Slot | Edited copy |
|------|------|-------------|
| backlog.mg3116.ac01 | editedOriginalShowsEachPlacesCounts | original |
| backlog.mg3116.ac02 | editedRestoredShowsEachPlacesCounts | restored |
