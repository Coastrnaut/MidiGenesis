# Data Model: MG-5385

Nothing new is stored; the report is that of MG-1641 (`SalvageReport`).

| Shown | From | Rule |
|---|---|---|
| Versions of the damaged song | total | = saved + the same as before + lost |
| Lost version | number, branch, time, reason code | in the order of the numbers |
| Branch that starts elsewhere | branch, earlier or empty first version | the new version's number isn't shown |
| Merges without their second branch | number of them | only when there are some |
| Not carried over | the kinds of the report | always |

Steps: refused restore or File > Salvage Damaged Song -> question -> nothing | salvage -> report | reason and no folder.
