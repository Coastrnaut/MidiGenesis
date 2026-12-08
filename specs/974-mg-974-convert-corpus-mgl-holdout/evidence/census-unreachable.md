# governance.r6_corpus_census: mutation groups that cannot be reached (spec Edge Cases, FR-010)

The census bodies (old and new) compare the census regenerated from the recorded evidence with the committed census and
the X8 Inputs table. Every recorded source listed in scripts/experiments/corpus_sources.json was lost from this machine
on 2026-12-07 (owner: regenerate); a checkout without them prints the skip line on both sides, byte-identical
(case skip-1 of census.mutation-cases.txt, pass/pass), and CTest counts that as skipped, never as passed.

A mirror with synthetic sources reaches only the first comparison: the regenerated census differs from the committed one
on both sides (case regen-inv-1, fail/fail). The other assertion groups sit after that comparison in the old test and
read figures that only the recorded data produce (X8 counts 54, 55, 46, 28 and 183, the A4 statement, the output-cap
verdict, record identities and labels, the planted evidence change on a copy of a recorded source). Their inverted
cases are therefore not run and are not counted as passed:

| group | assertion map rows | reason not reachable |
|---|---|---|
| counts | CC-002..CC-005 | need the recorded MG-286/MG-375 sources (X8 accepted-plan counts) |
| records | CC-006..CC-010 | need the recorded record set (identities, labels, reasons) |
| sections | CC-011..CC-019 | need the committed census regenerated from the recorded data (A4, output caps, holdout hash, sidecar pins) |
| privacy | CC-020..CC-024 | need recorded records to scan for request ids and reply text |
| planted | CC-025..CC-027 | plant a change into a temporary copy of a recorded source |

When the recorded sources are regenerated (owner decision of 2026-12-07), the inverted cases are to be added to
census.mutation-cases.txt and run on mirrors of the regenerated data, as the critique family does on synthetic mirrors.
