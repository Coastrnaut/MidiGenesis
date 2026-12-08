old: tests/scripts/pianoroll_keyboard_oracle.py assertions: 9 new: tests/scripts/pianoroll_keyboard_oracle.cpp
guard: old=if(Python3_EXECUTABLE) new=none (the program runs on mg_core_tests, present in every preset; the registration leaves the Python block)

Counting rule (research R6 applied to a script with no check() helper): one site per failure exit of the old oracle,
that is each `print(...)` followed by `return 1|2`, each expression that raised and ended the run (subprocess
`check=True`, each `int()`, the `CONVENTIONS[conv]` lookup), the per-value MISMATCH branch and the final verdict.
Subject: the `--dump` output of pianoroll_keyboard_check (mg_core_tests program), read as text only; the reference is
the note-number definition (12 names from C, sharps, black pitch classes {1,3,6,8,10}, octave p // 12 + (m - 5)).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 37 | len(argv) != 2 -> "usage: pianoroll_keyboard_oracle.py <pianoroll_keyboard_check> [--program NAME]" (exit 2) | usage | PRK-001 | equivalent |
| 39 | subprocess.run(..., check=True) raised on a non-zero exit (traceback, exit 1) | run | PRK-003 | equivalent |
| 45 | len(parts) != 4 -> "ERROR malformed line: <line!r>" | parse | PRK-004 | exact |
| 47.1 | int(parts[0]) raised on a non-integer pitch (traceback, exit 1) | parse | PRK-005 | equivalent |
| 47.2 | int(parts[3]) raised on a non-integer black flag (traceback, exit 1) | parse | PRK-006 | equivalent |
| 49 | CONVENTIONS[conv] raised KeyError on an unknown convention (traceback, exit 1) | parse | PRK-007 | equivalent |
| 54 | got != want -> "MISMATCH pitch <p> <conv> <what>: got <got!r>, want <want!r>" | compare | PRK-008 | exact |
| 57 | seen != expected -> "ERROR coverage: <k> of 384 pitch/convention pairs dumped" | coverage | PRK-009 | exact |
| 59 | summary 'keyboard oracle: <n> values compared, <m> mismatches'; exit 1 when m > 0 | compare | PRK-010 | equivalent |

Every message keeps the old text and gains a ` [<id>]` suffix. The black flag is an int in both versions, so its
MISMATCH values print without quotes, as Python's repr of an int.

Equivalent rows:
- PRK-001: the usage text names the new program and its test-only `--dump-file PATH` form (FR-011); exit code 2 kept.
- PRK-003: a non-zero exit, a start failure or the 300 s bound (CTest TIMEOUT) prints `ERROR <exe> --dump exited
  with <code>` and exits 1 instead of a traceback (the old call had no own timeout).
- PRK-005, PRK-006: a non-integer field prints `ERROR integer field: <text!r>` and exits 1 instead of a traceback.
- PRK-007: an unknown convention prints `ERROR unknown convention: <conv!r>` and exits 1 instead of a KeyError
  traceback.
- PRK-010: the summary line is printed exactly as before; the new program also exits 1 when the count is not 768
  (the old CTest pass expression already failed that case), so the verdict seen by CTest is unchanged.

New-only id (no old site): PRK-002 `--dump-file` unreadable (test-only input, mutation cases only).
Independence (T1): no piano-roll header, no product library; floor division and modulo follow Python for any pitch.
