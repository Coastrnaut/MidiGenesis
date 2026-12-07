# Contract: core.r7_note_identity and core.r7_linux_build_part2

## r7_note_identity_check <fixture dir>

- Reads `<fixture dir>/mgl/genres/{lofi_hiphop,pop,rnb,rock,trap}.mgl`; nothing else.
- Output lines: `planted <cell>: caught (notes differ, identity matches)` or `FAIL planted ...`;
  `PIN <cell>~<notes|identity> <hash> ok` or `FAIL PIN <cell>~<kind> <hash> MISMATCH (pin <pin>)`;
  final `r7_note_identity_check: OK (20 cells, 40 pins, planted change caught)` or `r7_note_identity_check: FAILED (...)`.
- Exit 0 OK; 1 a mismatch, a failed planted case or a song that does not parse/compile; 2 usage or unreadable fixture.
- CTest: `core.r7_note_identity`, PASS_REGULAR_EXPRESSION `r7_note_identity_check: OK`, TIMEOUT 600, every preset
  including core-only (Qt-free).

## r7_linux_build_check part2 <repo root>

- As MG-984's contract (`specs/984-mg-984-mg-core-gcc-clang-part-1/contracts/r7-linux-build-check.md`), part 2
  directories, empty allowlist, no pins. Final `r7_linux_build_check: OK (part2: <n> files, 0 findings)`.
- CTest: `core.r7_linux_build_part2`, PASS `r7_linux_build_check: OK`, TIMEOUT 300.
