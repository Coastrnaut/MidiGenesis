old: tests/scripts/pianoroll_drums_oracle.py assertions: 8 new: tests/scripts/pianoroll_drums_oracle.cpp
guard: old=if(Python3_EXECUTABLE) new=none (the program runs on mg_core_tests, present in every preset; the registration leaves the Python block)

Counting rule (research R6 applied to a script with no check() helper): one site per failure exit of the old oracle,
that is each `print(...)` followed by `return 1|2`, each statement that raised and ended the run (subprocess
`check=True`, `int()`), the per-value MISMATCH branch and the final verdict. Subject: the `--dump` output of
pianoroll_drums_check (mg_core_tests program), read as text only; the reference is the hand-written GM1 table.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 44 | len(argv) != 2 -> "usage: pianoroll_drums_oracle.py <pianoroll_drums_check> [--program NAME]" (exit 2) | usage | PRD-001 | equivalent |
| 47 | len(GM1) != 47 -> "ERROR reference table size" | compare | PRD-002 | equivalent |
| 49 | subprocess.run(..., check=True) raised on a non-zero exit (traceback, exit 1) | run | PRD-004 | equivalent |
| 55 | len(parts) != 4 -> "ERROR malformed line: <line!r>" | parse | PRD-005 | exact |
| 57 | int(parts[0]) raised on a non-integer note (traceback, exit 1) | parse | PRD-006 | equivalent |
| 63 | got != want -> "MISMATCH note <n> <what>: got <got!r>, want <want!r>" | compare | PRD-007 | exact |
| 65 | seen != set(range(128)) -> "ERROR coverage: <k> of 128 notes dumped" | coverage | PRD-008 | exact |
| 67 | summary 'drums oracle: <n> values compared, <m> mismatches'; exit 1 when m > 0 | compare | PRD-009 | equivalent |

Every message keeps the old text and gains a ` [<id>]` suffix (ids never match the CTest pass expression).

Equivalent rows:
- PRD-001: the usage text names the new program and its test-only `--dump-file PATH` form (FR-011); exit code 2 kept.
- PRD-002: the table is a hand-written array; the run-time check counts its non-empty names (47) instead of len().
- PRD-004: a non-zero exit, a start failure or the 300 s bound (CTest TIMEOUT) prints `ERROR <exe> --dump exited
  with <code>` and exits 1 instead of a Python traceback. The old call had no own timeout; 300 s equals the test's
  TIMEOUT.
- PRD-006: a non-integer note prints `ERROR note number: <text!r>` and exits 1 instead of a traceback (int() accepts
  surrounding whitespace and one sign; so does the new parser).
- PRD-009: the summary line is printed exactly as before; the new program also exits 1 when the count is not 384
  (the old one exited 0 there, but its CTest pass expression `384 values compared, 0 mismatches` already failed it),
  so the verdict seen by CTest is unchanged.

New-only id (no old site): PRD-003 `--dump-file` unreadable (test-only input, mutation cases only).
Independence (T1): no piano-roll header, no product library; the dump is read through tests/harness subprocess.h.
