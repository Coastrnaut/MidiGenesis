# Data Model: MG-1314

## ChargeBasis (new, derived)
`released` | `billed` | `booked`, from one `ProviderAttemptRecord` by the `attemptCharge` rule (research R1).

| Attempt | Basis |
|---|---|
| failed_unsent; cancelled, not dispatched | released |
| reserved, dispatched, uncertain; cancelled after dispatch | booked |
| completed / failed_sent, usage not known | booked |
| completed / failed_sent, usage known, reported cost known | billed |
| completed / failed_sent, usage known, no reported cost, reservation cost known | booked (charged at reservation) |
| completed / failed_sent, usage known, no cost known at all | billed, unknown cost |

## SpendGroup (new, read-only)
| Field | Type | Rule |
|---|---|---|
| attempts | int | attempts with this basis |
| knownCostMicros | int64 | sum of `attemptCharge(a).costMicros` where known |
| unknownCostAttempts | int | attempts of the group whose charge cost is unknown |

## SpendSplit (new, read-only)
- billed, booked (SpendGroup); released (int).
- Invariants: billed.knownCostMicros + booked.knownCostMicros == sumUsage(...).knownCostMicros;
  billed.unknownCostAttempts + booked.unknownCostAttempts == sumUsage(...).unknownCostAttempts;
  billed.attempts + booked.attempts + released == attempts.size().

## CostTokenView (extended)
- split (SpendSplit), filled from the same snapshot as `totals`.

## ActivityCost (extended)
- billedAttempts, billedCostMicros, billedUnknown, bookedAttempts, bookedCostMicros, bookedUnknown (copied from the view);
  `knownCostMicros` unchanged.

No stored field, no migration, no event.
