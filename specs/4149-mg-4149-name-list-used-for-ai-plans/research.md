# Research: MG-4149

**Decision 1**: The file lies in the folder that already holds the consent store, `name-list.txt`.
Rationale: the window and the command line find that folder in the same way (MG-896), so both use the same list.
Alternatives: an entry in the window's own settings (the command line can't read those on every platform); an option of the command (the
person would have to repeat it, and it would stand in recorded command lines).

**Decision 2**: The list is read again before each question and each check of a repair.
Rationale: the file is small, and a change counts at once. A copy in memory could be older than the file.

**Decision 3**: Plain UTF-8 text only. A file with zero bytes or invalid UTF-8 is an error that says "save it as UTF-8 text".
Rationale: a list saved as UTF-16 would otherwise be read as names that never match, which is false safety.
Alternative: guess the encoding. Rejected: a wrong guess is silent.

**Decision 4**: Beyond ASCII these count as letters next to a match: Latin letters with accents (U+00C0 to U+024F without × and ÷, U+1E00 to
U+1EFF; ª, µ, º), combining marks, Greek and Cyrillic (U+0300 to U+052F without the two Greek punctuation marks, U+1F00 to U+1FFF).
Everything else ends a word.
Rationale: "Vel" must not match in a longer word with an accent, and must match between curly quotation marks. In a script without blanks
between words a name stands directly next to other words; if those counted as letters, a listed name would slip through.
Alternative: count every character beyond ASCII except the punctuation blocks. Rejected for that reason, and signs and pictures would count.

**Decision 4b**: `MIDIGENESIS_NAME_LIST=none` means no list.
Rationale: without it, a private list on a tester's computer would change the results of the project's own tests.
Alternative: name an empty file for the tests. Rejected: an empty list is a list, and the result then holds `names_checked: 0`.

**Decision 5**: The refusal keeps the plan's own words, as MG-1977 decided. They are part of the answer that is stored and that the AI wrote.
