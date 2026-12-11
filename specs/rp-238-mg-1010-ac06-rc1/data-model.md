# Data model: RP-238

| Entity | Fields | Rules |
|---|---|---|
| Receipt row | entry id, build id, attempts, retries, successes, billed per attempt (count, min, median, max), billed per success, booked worst-case, booked reconciled, billed minus reconciled, estimate (optional, labelled), sources (path, sha256), notes | one per RC1 entry of RP-192; USD at source precision; "uncertain" with reason when a source is missing |
| Source file | path, sha256, kind (provider export / spend ledger / attempt summary / price table), build id | released after X06 |
| Review record | reviewer, date EST, rows checked, result | reviewer wrote no part of the receipt |

State: `fixed` (research lead commit, before X06) -> `filled` (after X06 and RP-192) -> `reviewed` (PASS or failing rows).
