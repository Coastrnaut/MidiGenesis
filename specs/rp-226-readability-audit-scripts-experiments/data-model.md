# Data model: RP-226

| Entity | Fields | Rules |
|---|---|---|
| File row | path, lines, functions, regex sites (count, lines), long functions (name, line, length), branchy functions (name, line, points), hidden logic (kind, line), retention rule, proposed change, equivalence test kind | one per tracked `.py` file; "none" when nothing is flagged |
| Work packet | id WP1.., files, change, equivalence test, order class (removal / plain-string / existing command / new command / waits on rule) | ordered by class, then by number of findings |
