# Contract: cmake/qualification.cmake

```
cmake -DMODE=bind-technical -DSOURCE=<checkout> -DEVIDENCE=<dir> -DAREA=<id> -DLOG=<run log> [-DRECORD=<mg1096 json>] -P cmake/qualification.cmake
cmake -DMODE=bind-owner     -DSOURCE=<checkout> -DEVIDENCE=<dir> -DFILE=<owner-filled json> [-DSAMPLES=<installed sample list>] -P cmake/qualification.cmake
cmake -DMODE=summary        -DSOURCE=<checkout> -DEVIDENCE=<dir> -DREPO_CHECK=<exe> -P cmake/qualification.cmake
```
- bind-technical: refuses unknown area or a log without a result line; prints `qualification: bound <area> <status>`.
- bind-owner: validates the template schema and candidate == HEAD; prints `qualification: bound <area>/<kind>
  <status>` per area it binds (AC01 binds two, AC04/AC05 two); `REFUSED <reason>` and exit 1 on a bad file.
- summary: writes `<EVIDENCE>/summary.txt`; exit 1 when an evaluation area line is missing from the summary; never
  prints "qualified" for an area not complete.
- A starter review file needs -DSAMPLES (the installed sample list, passed by the operator); without it bind-owner
  refuses the review. The planted test passes its own list; nothing reads docs/ by default.
- None of the modes writes into SOURCE.

CTest: `governance.r8_qualification` (prints `qualification_fixture: OK`; SKIPPED without git).
