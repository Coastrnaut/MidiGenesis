# Data model

| Entity | Fields | Rules |
|---|---|---|
| Key stretch | first bar, last bar (from 0, inclusive), key | stretches are in bar order, touch each other, cover the melody's bars exactly; neighbours have different keys |

Nothing new is stored. The report of a harmonize call carries the list of stretches.
