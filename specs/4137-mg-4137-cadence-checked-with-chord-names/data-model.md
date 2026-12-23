# Data model: MG-4137

## CadenceReading (mgl, new)
| field | meaning |
|---|---|
| checked | both chords were read as degrees of the key in force |
| type | "authentic" / "half" / "plagal" / "deceptive" / "none" (cadenceName), valid when checked |
| reason | when not checked: "<chord> cannot be read in <key>" or "there is no key" |

## HeardCadence (effects, extended)
| field | change |
|---|---|
| goal | new: "met", "missed" or "not_checked" |
| goalReason | new: text when goal is missed or not_checked |
| confirmed | now goal == met and the heard chords are the planned ones |

JSON adds `goal` and `goal_reason` next to `confirmed`; no field is removed or renamed.
