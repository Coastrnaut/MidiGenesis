old: tests/scripts/midi_info.py assertions: 1 new: tests/scripts/midi_info.cpp
guard: old=if(Python3_EXECUTABLE) new=none (the whole metre block in tests/cli/CMakeLists.txt: the three cli.generate_profile_metre_<preset> generate tests and the three _check tests)

Counting rule (research R6): the old helper has no check/assert call. Its one assertion is implicit: it parses every
track of the file before it prints `timesig=<first time signature>`, so a file it cannot read raises (exit 1, no
`timesig=` line) and the CTest pattern `timesig=<metre>` judges the value. The new program keeps the same reader
semantics (research R4: no chunk magic check, running status kept across meta and SysEx events, meta data slices
clipped at the end of the file, any other read past the end is an error) and prints `error: <file>: <reason> [id]`
with exit 1 instead of a traceback. Subject: the generated SMF file only; the product's SMF code is never used.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 27 | every track parsed (IndexError / struct.error / ZeroDivisionError raised) before `print(f"timesig=...")`; pattern `timesig=<metre>` | timesig | MI-001 | equivalent |

Equivalent row: the old failure was an uncaught Python exception (traceback on stderr, exit 1, nothing printed for
that file); the new failure is one `error:` line on stdout and exit 1, with nothing printed for that file before it.
In both, no `timesig=` line follows a read failure, so the CTest pattern cannot match. The information line keeps the
old spelling (Python list syntax, `round(x, 2)` tempos in shortest float form, length with half-to-even rounding);
CTest does not read it.
