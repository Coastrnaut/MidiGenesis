# Data model: fixture and table

Bars 1 to 4 are 4/4 (0 to 7680), bars 5 to 9 are 7/8 (7680, 9360, 11040, 12720, 14400, end 16080). Regenerated: bars 3 to 7.

`protected.txt` has one line for each protected note: `note <track> <pitch> <start> <length> <velocity> <lock kind>`. Each line
stands for one note, and no two lines are equal. Lines starting with `#` are comments.

| Lock | Protects |
|---|---|
| note | two Lead notes: one starts before the edited bars, one is held over the change |
| range, bars 5 to 6, Pad | every Pad note that sounds in 7680 to 11040, also one that starts before it |
| section, bar 6 | every note that sounds in 9360 to 11040, here a Keys note held over the change |
| track | the Bass, whose pedal sounds from bar 4 into bar 7 |
