# Research: MG-3785

- Decision: start directly. Rationale: `cmake -E env` returns 1 for every abnormal end of its child. The variables are then set and put back in the script.
  Alternatives considered: a small starter program of our own (one more program to build and to keep, for the same number).
- Decision: a table of CMake's words. Rationale: `execute_process` reports statuses 0xC… it knows as words ("Access violation", "Stack overflow" and others; found in
  cmake.exe 4.4.0) and the rest as "Exit code 0x…"; codes such as 0xE06D7363 come as a negative number. Words that aren't in the table stay words.
  Alternatives considered: print CMake's words (they differ between versions, and a missing DLL has only a number).
- Decision: move the reader of DLL lists, don't write a second one. Rationale: `lab-bin` has it, tested by governance.lab_bin_drop.
  Alternatives considered: `dumpbin` (needs the developer tools on the checking machine).
- Decision: the script's part is its own file. Rationale: a test can then look at the variables after a start; `check_package.cmake` ends the whole process.
  Alternatives considered: test the whole package check only (it can't show the caller's variables).
- Decision: a DLL is part of Windows when its name is an API set or the file is in System32 of the checking machine. Rationale: these are the places that the clean
  search path leaves. Alternatives considered: a fixed list of Windows DLLs (it gets old, and it would name DLLs that are there).
