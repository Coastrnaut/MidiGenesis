# Data model: MG-4576

**Lane range**: dialect, lane, lowest, highest note; both ends belong to it. Funk: 20 lanes, values as in the judge; FX is 0 to 127. Industrial: none.

**Range finding** (not stored):

| Field | Rule |
|---|---|
| kind | `instrument`, `kit_silent`, `kit_untested` |
| lane | lane code |
| side | `low` or `high`; absent for a kit |
| notes | different notes, low to high, at most 6, then a number of others |
| limit | nearest allowed note; only for `instrument` |
| place | `lane`, `section`, `section_bar`, `song_bar` of the first note's own written step; `places`: number of different song bars |
| line | line of the chart, 1 or more |
| count | all notes concerned that the export writes, 1 or more |
| song bars | different, rising, at most 6, then a number of others |
| map lane | the lane's name in the map; only for a kit |

**Key map** (outside the project): lanes with name, number (digits before the first space of the name), keys that sounded, keys that were tested, shift; hash
of the kit's file, optional.

**Kit comparison**: `same`, `other` (map not used), `not_compared` (map used, a line says so).
