# Data model: MG-1978

## PlanLengthFit (mgl, Qt-free)

| Field | Type | Rule |
|-------|------|------|
| planSeconds | double | sum over bars (pickup first) of 4 x numerator / denominator quarters x 60 / tempo in force |
| briefSeconds | double | > 0 (brief length) |
| toleranceSeconds | double | max(0.1 x briefSeconds, one bar of the last section) |
| fits | bool | abs(planSeconds - briefSeconds) <= toleranceSeconds |

`planLengthFit(doc, briefSeconds)` returns nullopt when briefSeconds <= 0 or the plan has no sections.

## Stored plan event key `length_fit` (optional)

`{"plan_seconds": 60.0, "brief_seconds": 180.0, "tolerance_seconds": 18.0}` written only when the plan does not fit.
Absent = no notice (old events and fitting plans).
