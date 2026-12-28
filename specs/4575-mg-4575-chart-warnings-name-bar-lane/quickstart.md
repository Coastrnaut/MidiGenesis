# Quickstart: check MG-4575

1. Write the four charts of the spec. `midigenesis chart lint FILE --dialect funk`: one warning each, with lane, section, bar and song bar.
2. The same with `midigenesis midi-export FILE --dialect funk --out X.mid`; the hash of X.mid equals that of the program before.
3. Repair each chart as its warning says (for the bend: `BEND 13 -2 > -2 3.7`) and check again: no warning. With 3.5: none either.
4. `ctest -R "mg4575|factory_judge"`.
