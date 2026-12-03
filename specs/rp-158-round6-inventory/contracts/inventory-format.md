# Contract: docs/lab/round6/inventory.md format

1. Header lists pinned revision, date, sources, gap-type legend and the Round 5 status snapshot.
2. One `### CXX - title` section per claim, in pillar order, each with a markdown table whose header is exactly
   `| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |`
   and exactly four body rows R1..R4.
3. Column (e) cell starts with one of: `software-missing`, `experiment-missing`, `both`, `none`, `literature-only`.
4. A `## Roll-up` section with a table `| Pillar | software-missing | experiment-missing | both | none | literature-only |`
   whose numbers equal the recount (checked by the quickstart script).
5. A `## Cross-cutting gaps` and a `## Candidate Round 6 work` section.
6. A `## Citation spot-check` section listing >=20 checked `path:line` entries (>=1 per claim) with result.
