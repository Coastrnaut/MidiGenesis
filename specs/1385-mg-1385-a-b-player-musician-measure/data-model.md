# Data model

| Item | Fields | Rules |
| --- | --- | --- |
| Section reference | name, first bar, number of bars | unique in the result; ordered by first bar, then length, then name |
| Entry | measured or not, raw value, normalised value, confidence, reason | a reason is always set when not measured; values are then not used |
| Section line | metric, units, version index, entries | as many entries as section references |
| Result | sections, lines, metrics left out | lines in metric order, then version order; at most 8 metrics |

Nothing is stored.
