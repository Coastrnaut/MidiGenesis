# Tasks: plan check hints the ASCII accidental and names a too-deep reference chain (MG-2348)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/validate-output.md

**Feature CTest regex**: `^(backlog\.r8_075\.ac0[12]|test_mgl_lexer|unit\.r6_mcp_validate_matches_cli|core\.r6_mgl_diag_(registry|quality|locators))$`;
touched areas: `cli\.mgl.*`, `mgl\..*` (includes the MG-166 campaign `cli.mgl_fuzz_corpus`, tests/mgl/CMakeLists.txt:103-108) and `ctest --preset agent-ninja-product` (tests/ CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: the sharp hint returned for every non-ASCII character → ac01 case `other` (é) fails.
- F2: U+266D mapped to the sharp hint → ac01 case `flat` fails.
- F3: the too-deep message names only the item at the limit → ac02 case `chain70` fails (start name missing).
- F4: the depth check moved to `> 63` → ac02 case `chain64` fails (refused).
- F5: the code changed to `mgl.motif.chain_too_deep` → ac02 fails on its code check (the code must stay `mgl.motif.too_deep`).

## Phase 1: Setup

- [x] T001 Add fixtures tests/fixtures/mgl/robust/sharp.mgl (`F♯4` in a melody), flat.mgl (`B♭3`), natural.mgl (`F♮4`),
  other.mgl (`TRACK é`), chain70.mgl (PHRASE P70 declared first, each Pk refers to Pk-1, P1 plays THEME T),
  chain64.mgl (64 levels), theme_chain70.mgl (THEME T70 FROM T69 ... ), all UTF-8 without BOM
- [x] T002 Add tests/mgl/cli/robust_hints.cmake (inputs -DMG, -DFX, -DCASE=ac01|ac02) running `midigenesis mgl validate`
  text and `--json` per fixture and checking exit code, code, line:column and the hint or message text; register
  `backlog.r8_075.ac01` and `backlog.r8_075.ac02` in tests/mgl/CMakeLists.txt (TIMEOUT 300)

## Phase 2: User Story 1 - ASCII accidental hint (P1)

- [x] T003 [US1] In src/mgl/lexer.cpp at the `uc >= 0x80` branch (:188), read the next three bytes; for E2 99 AF give
  "write the sharp as '#', as in F#4", for E2 99 AD "write the flat as 'b', as in Bb3", for E2 99 AE "MGL has no natural
  sign; write the plain letter, as in F4"; any other code point keeps "names and keywords are ASCII; put free text in a
  quoted string"; code, message and location unchanged; `advanceCodePoint()` as today

## Phase 3: User Story 2 - name the too-deep chain (P1)

- [x] T004 [US2] In src/mgl/motif.cpp change `tooDeep(depth, path, loc)` to also take the item kind and name; message
  "references nest deeper than 64 levels: <kind> '<start>' reaches <kind> '<name>'" with start = `path_.front()` (the
  item itself, named once, when `path_` is empty); update the four calls: `theme()` (:295, :306) and `phrase()` (:417, :430); hint, code
  `mgl.motif.too_deep`, path and location unchanged; limit `kMaxMotifDepth` = 64 unchanged

## Phase 4: Polish

- [x] T005 (decision 494, amendment 001: planted runs not made) Run planted faults F1-F5, record and revert
- [x] T006 Run the feature regex, touched areas and the product preset through the test token; `git diff` shows no change
  under tests/fixtures/mgl/lex/ or tests/r6/mgl/diagnostics/ (gate 44, run 20270102T080124Z at 32a6bad528: product suite green;
  the lead listed the files of every commit that names MG-2348: none lies in these two folders)

## Dependencies

T001-T002 first; T003 and T004 touch different files and can run in parallel ([P] in practice); T005-T006 last.

## Implementation strategy

US1 and US2 are both small and independent; either is a complete increment.

## Phase 5: Convergence

- [x] T007 Regenerate resources/mgl/diagnostics.json (with its hash row in resources/MANIFEST.json) once for the whole
  group: the template of `mgl.motif.too_deep` now ends in the name of the chain's item; `governance.r6_mgl_diag_registry_fresh`
  is red until then, per plan: message of `mgl.motif.too_deep` (partial)
