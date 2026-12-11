# Data model: RP-193

| Entity | Fields | Rules |
|---|---|---|
| Block | id R-1..R-6, arm, planned units, unit, planned USD, status | planned from protocol §3 / EXP 749-754; status "[T6]" |
| Check | block, id, name, definition line, evidence item, verdict, evidence citation | verdict one of pass / fail / not verifiable (missing item) / not applicable (block not run); "[T6]" until fill |
| Fit-log row | F1-F6, value, source | "[T6]" until fill |
| Spend row | block, planned USD, billed USD (wire logs), booked USD (spend-total), gap | gap labelled "unreconciled, under review", never zero |
