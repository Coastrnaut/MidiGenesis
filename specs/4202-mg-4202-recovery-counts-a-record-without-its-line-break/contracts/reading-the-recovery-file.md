# Contract: reading the recovery file

1. Look for the text `MGJ1 ` from the start.
2. The header is the text up to its line break, which must come before the next `MGJ1 `.
3. The song starts behind that line break. It has the stated length and ends at or before the next line break, or at the end of the file.
4. The record counts when the check sum of the song fits.
5. After a record that counts the search goes on at the first character behind the song, otherwise at the next `MGJ1 `.
6. The last record that counts is the result. Without one: `journal.empty`, "no complete snapshot in recovery journal", as before.

Work: each character is looked at a fixed number of times (search for `MGJ1 `, line break of a header, line break of a song, check sum).
