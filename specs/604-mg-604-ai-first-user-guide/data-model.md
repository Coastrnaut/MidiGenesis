# Data model: MG-604 AI-first user guide

## Flow step (in the guide)
`### Step N: <name>` with N = 1..11 in order; keyword per step (case-insensitive substring of the name):
1 open, 2 compose with ai, 3 accept, 4 connect, 5 brief, 6 plan, 7 generate, 8 approve, 9 edit, 10 review, 11 export.
Each step section cites at least one registered test (the existing `trace` rule applies to every `### ` section).

## Obsolete name (in the checker)
`(path, reason)`: retired catalogue menus (`home.type == "retire"` and `kind == "menu"`, path from the id
`menu:A/B` → `A > B`) plus `View > Composer workbench` (Round 3 first-run review step). A bold path equal to or
starting with an obsolete path is an `OBSOLETE` defect.

## Defect classes added
`FLOW` (missing, duplicated or out-of-order step; step name without its keyword), `OBSOLETE` (MG-604 rule).
