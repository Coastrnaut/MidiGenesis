# Data model: MG-5031

Evidence of a finding that the height order misses:

| Field | Meaning |
|-------|---------|
| from, to | tick and all sounding pitches, as in every parallel finding |
| ranks | places of the upper and the lower part at the second onset |
| ranks_before | the same at the first onset; never equal to `ranks` |
| by_part | true; not there on other findings |

`tracks` holds the two parts. For every rate: (findings without by_part + counted places) / observations = the recorded value.
