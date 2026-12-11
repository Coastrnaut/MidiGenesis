# Research: MG-1164

## R1. CTest label matching
- Finding: CTest `-L` and preset `filter.include.label` treat the value as a regular expression; a value made only of
  letters, digits and `_` matches as a plain substring.
- **Decision**: group labels contain only `[a-z0-9_]` (spelled out in the check as a character list) and none is
  contained in another (FR-004), so substring matching equals exact matching. The anchors `^...$` can then be dropped.

## R2. Assigning `governance_docs`
- **Decision**: after all tests are registered, a CMake loop over the directory's tests adds the label to each test
  whose name starts with `governance.` or `docs.` (`string(FIND ... ) EQUAL 0`, no regex). The check's FR-014 set
  comparison catches a test registered in a subdirectory the loop does not reach.
- **Alternative**: label at each registration call (hundreds of edits; rejected).

## R3. Excluding by label
- **Decision**: the 9 core presets use `filter.exclude.label: "governance_docs"`; the full Release presets have no pattern filter and stay as they are.

## R4. Gate selection
- **Decision**: `GATE_TEST_LIST` file read with `file(STRINGS)`, blank and `#` lines dropped, passed to ctest with
  `--tests-from-file` (CTest 3.29+) or, when the running CTest is older, converted to an exact-name list by the tool as
  the waiver list is; `GATE_TEST_LABEL` passes `-L <label>`; `GATE_TEST_REGEX` stops with a message naming both.
- The waiver `-E ^name$` stays: built by the tool from exact names, the one listed exception (FR-008).

## R5. macOS core job
- Finding: macos-ci.yml line 221 uses `-E '^(governance|docs)\.'` and line 414 a `grep -vE '^(governance|docs)\.'`.
- **Decision**: replace with `-LE governance_docs`; line 414's name listing uses `ctest -N -LE governance_docs`.

## R6. CLAUDE.md
- Engineering lines at this base: 83 (`ctest -R ...`), 96, 100, 122; line 385 is the "Research lead" section (RP-236).
- **Decision**: the replacement wording is drafted in spec.md (section "Draft CLAUDE.md wording"); the implementing
  agent does not edit CLAUDE.md; the lead commits the text after the owner confirms it in the lead session.
