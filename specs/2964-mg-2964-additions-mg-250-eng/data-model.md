# Data model: Genre catalogue blocks and energy entry (MG-2964)

| Entity | Fields | Rule |
|--------|--------|------|
| Catalogue block | name, feature id, first index, count, ids | historical 0/10, mg250 10/42, mg635 52/5, mg3743 57/2; total 59 |
| Thresholded role | profile, track name, minimum energy (> 0) | rests where section energy < minimum energy |
| Energy finding | profile, track, section index, section energy, threshold, note start | "sounds below threshold" or "first entry below threshold" |
