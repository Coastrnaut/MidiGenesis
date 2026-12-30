# Research: MG-3785

- Decision: start directly. Rationale: `cmake -E env` returns 1 for every abnormal end of its child. The variables are then set and put back in the script.
- Decision: a table of CMake's words. Rationale: `execute_process` reports statuses 0xC… it knows as words ("Access violation", "Stack overflow" and others; found in
  cmake.exe 4.4.0) and the rest as "Exit code 0x…"; codes such as 0xE06D7363 come as a negative number. Words that aren't in the table stay words.
- Decision: move the reader of DLL lists, don't write a second one. Rationale: `lab-bin` has it, tested by governance.lab_bin_drop.
- Decision: the script's part is its own file. Rationale: a test can then look at the variables after a start; `check_package.cmake` ends the whole process.
