# Research: MG-1083 slice A

- R1 Kind rules. Decision: a file started by a research.r7_equiv_* test only is historical-parity (route
  extended-after-audit); a file started by any other test is active-check, except the two workspace oracles under
  tests/scripts (oracle); a file started by no test is a helper (slice of its first active importer, else the
  historical route). Rationale: the plan's two routes; R8F35 "convert only if active".
- R2 Starting tests from the build listing (recorded, not recomputed in the check). Alternative: recompute in CTest from
  a listing (rejected: the check would depend on a configured build and a 6 MB JSON read, FR-006).
- R3 Slices by area folder (~3 h each), named MG-1083-B.. until the lead allots ids (cycle-time rule 7).
