# Feature Specification: mg_core part 2 portable for GCC and Clang, and cross-platform note identity

**Feature Branch**: `feat/mg-983-985-linux-build` (group L1; spec directory `specs/985-mg-985-mg-core-gcc-clang-part-2`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-985 (Round 7 L1): Portable fixes in src/generators, src/analysis, src/evolution and
src/composer; scheduled after G4, G5b and G7b merge. A CTest pins notes_sha256 and identity_sha256 of the dev fixture
songs, seeds and arms, so the Windows and the Linux build must give the same realised notes (reproduction-rules.md: no
tolerance for notes). Determinism criteria (lead decision 2026-12-06). Acceptance: Windows Release outputs
byte-identical on the dev fixtures (pinned note and SMF hashes); Linux build warning-clean; the pinned hashes pass on
Windows and on Linux, and the Linux CI job (MG-993) runs this comparison; a mismatch caused by a tie is reported with
the comparator site and fixed in its own scoped feature (MG-994..MG-999 reserved), never by changing the pinned Windows
hashes; a planted change fails; `ctest --preset windows-msvc-release -R
\"^(core\.r7_linux_build_part2|core\.r7_note_identity)$\"` passes."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, group L1 and section 3 (c). Predecessors:
MG-984 (same branch; supplies the portable-source scan), MG-922 (G4), MG-928 (G5b) and MG-905 (G7b). G4, G5b and G7b
are not on main at specify time; they add part 2 files, so the scan and the pins are re-run after the final
`git merge main`.

**Verification limit (stated plainly)**: this host has no GCC, Clang or CMake on Linux and nothing may be installed.
The fixes are made by review. A Linux build of these libraries, its warning state and the Linux side of the note
identity comparison are **unverified** by this feature and are first exercised by the Linux CI job (MG-993). This
feature never claims a warning-clean Linux build or a Linux note-identity pass.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Part 2 sources carry no Windows-only or MSVC-only code (Priority: P1)

The Linux build (MG-993) compiles the generators, analysis, evolution and composer sources. A Windows header, an
MSVC-only keyword or pragma, a Microsoft-only CRT name or an unguarded platform macro there would stop that build.
Part 2 must have none; since the platform seam (MG-986) moved the one platform-conditional site in src/evolution, part 2
needs no allowlist.

**Why this priority**: these constructs fail the Linux build outright.

**Independent Test**: `core.r7_linux_build_part2` runs the planted self-test, then scans part 2 and reports 0 findings.

**Acceptance Scenarios**:

1. **Given** the part 2 sources, **When** the scan runs, **Then** it reports no Windows header, no MSVC-only
   construct, no Microsoft-only CRT name and no platform macro (the part 2 allowlist is empty).
2. **Given** the planted texts of MG-984 (one per rule, plus one whose violations sit only in comments and literals),
   **When** the self-test runs in part 2 mode, **Then** each rule's text is reported with that rule and the
   comment/literal text is not reported.

---

### User Story 2 - Every standard-library name in part 2 has its header (Priority: P1)

MSVC's standard library pulls many headers in through others; libstdc++ and libc++ do not. Every standard-library name
on MG-984's checked list used in a part 2 file must come from its own header in the file's include closure.

**Why this priority**: missing headers are the most common cause of a first Linux build failing.

**Independent Test**: the same scan's header rule reports 0 findings on part 2.

**Acceptance Scenarios**:

1. **Given** part 2 after the fixes, **When** the header rule runs, **Then** every listed name used in a file is
   covered by its header in the file's include closure.
2. **Given** review found about 21 candidate sites with an exploratory map before the fixes, **When** the fixes land,
   **Then** every site the final header map reports gets the direct include and nothing else in those files changes.

---

### User Story 3 - The same realised notes on every platform (Priority: P1)

A reproduction on Linux (reproduction-rules.md) allows no tolerance for notes: the same song, seed and engine arm must
give exactly the same notes as the Windows build. Pinned note hashes, taken from the Windows Release build before any
part 2 source edit, are compared on every platform, so a standard-library difference (for example an unstable sort
that orders equal keys differently) shows up as a named cell, not as a silent drift.

**Why this priority**: it is the evidence that a Linux reproduction is a reproduction at all, and it proves the part 2
include fixes leave Windows outputs byte-identical.

**Independent Test**: `core.r7_note_identity` compiles each dev fixture song for each seed and arm, computes both note
hashes and compares them with the pins; a planted one-note change fails.

**Acceptance Scenarios**:

1. **Given** the 5 dev fixture songs in `tests/fixtures/mgl/genres`, the 2 seeds and the 2 arms (20 cells), **When**
   the test runs on Windows, **Then** all 40 hashes (notes and identity per cell) equal their pins.
2. **Given** one cell's realised notes with one note's velocity changed by one (planted), **When** its hashes are
   compared, **Then** the comparison fails and the report names that cell (song, seed, arm) and which hash differs.
3. **Given** a run on another platform whose hashes differ in a cell, **When** the test reports, **Then** it fails
   naming the cell; the cause is fixed in the comparator in its own scoped feature (MG-994..MG-999), never by changing
   a Windows pin.

### Edge Cases

- Part 2 files added by G4, G5b or G7b after specify time: the scan covers whatever part 2 files exist after the final
  `git merge main`, and new findings are fixed in this feature with include lines only.
- A new merged file changes a pinned cell on Windows: that is not a portability matter; the pins stay those of the
  base build, and the change is reported to the lead as a byte-identity regression of the merged feature.
- A song that fails to parse or compile: a failure naming the song, never a skipped cell. A missing or unreadable
  fixture song: a usage/input failure (exit 2), never a pass.
- A result that depends on library behaviour (for example the order of equal keys under an unstable sort) and differs
  between platforms: the test fails naming the cell (it cannot tell the cause itself); the fix feature (MG-994..MG-999)
  classifies the cell library_unspecified (not reproduced) until the comparator is fixed, never a pass.
- Violations inside comments or string literals: not reported (MG-984's scan).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Part 2 is every `.h` and `.cpp` file under `src/generators`, `src/analysis`, `src/evolution`,
  `src/composer` and `include/midigenesis/{generators,analysis,evolution,composer}`.
- **FR-002**: Part 2 MUST satisfy MG-984's rules win-header, msvc-construct and ms-crt (MG-984 FR-002..FR-004), with
  the same rule definitions.
- **FR-003**: Part 2 MUST contain no platform macro (`_WIN32`, `_WIN64`, `_MSC_VER`, `__MINGW*`); its allowlist is
  empty.
- **FR-004**: Every standard-library name on MG-984's checked list used in a part 2 file MUST be covered by its header
  in the file's include closure (MG-984 FR-006, the same header map).
- **FR-005**: Every site the final header map reports MUST get the direct standard include; the fixes add include
  lines only.
- **FR-006**: CTest `core.r7_linux_build_part2` (Qt-free, core test runner) MUST run MG-984's planted self-test and then
  the part 2 scan; it reports OK only when both pass.
- **FR-007**: CTest `core.r7_note_identity` (Qt-free, core test runner) MUST, for each song in
  `tests/fixtures/mgl/genres` (lofi_hiphop, pop, rnb, rock, trap), each seed (1 and 20261203) and each engine arm
  (default and boundary-aware), compile the song with the declared engine family and the default engine fallback, and
  compute the seam's notes hash and identity hash (the scored-notes rule of the metric seam), giving 20 cells and 40
  hashes. The engine family is not an arm.
- **FR-008**: The 40 pins MUST be taken from the Windows Release build of this branch before any part 2 source edit,
  recorded in the test source with that revision, registered in `tests/fixtures/pins-manifest.json` as determinism
  pins, and compared on every platform with no tolerance.
- **FR-009**: The note identity test MUST run a planted case first: in memory, on the first cell (lofi_hiphop, seed 1,
  default arm), the first note of the first track that has notes gets its velocity changed by one (down when it is 127,
  else up), and that cell's notes-hash comparison must fail while its identity hash (pitch only) still matches; no
  fixture file is changed; the test reports OK only when the planted case fails and all 40 pins
  match.
- **FR-010**: A mismatch MUST be reported with the cell (song, seed, arm), the hash kind (notes or identity), the
  computed and the pinned value; the fix belongs to its own scoped feature (MG-994..MG-999), never a pin change.
- **FR-011**: Windows Release outputs MUST stay byte-identical: the 40 note pins and MG-984's 4 pins pass and the full
  Windows Release ctest passes after the fixes.
- **FR-012**: The spec, plan and report MUST state the Linux build, its warning state and the Linux side of the note
  identity as unverified until MG-993.

### Key Entities

- **Cell**: song, seed, arm; carries a notes hash and an identity hash.
- **Pin**: cell and hash kind to SHA-256, taken on Windows Release before part 2 edits.
- **Part 2 scan**: MG-984's rules and header map applied to the part 2 directories with an empty allowlist.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(core\.r7_linux_build_part2|core\.r7_note_identity)$"` passes.
- **SC-002**: The part 2 scan reports 0 findings; the self-test catches 6 of 6 planted rule cases and leaves the
  comment/literal case unreported.
- **SC-003**: All 40 note pins (20 cells x 2 hashes) match on Windows after the fixes; the planted one-note change
  fails; the full Windows Release ctest passes.
- **SC-004**: The fix diff in part 2 sources consists of added `#include` lines only (0 other changed lines).
- **SC-005**: 0 claims of Linux build, warning or note-identity results; each is named unverified until MG-993.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Does the note identity test itself report library_unspecified when a platform's hash differs? → A: No; it fails
  naming the cell, and the fix feature (MG-994..MG-999) classifies it library_unspecified until the comparator is fixed.
- Q: Is the engine family an arm of the note identity grid? → A: No; the arms are the two engine modes, with the
  declared engine family and the default engine fallback (FR-007).
- Q: How is the planted one-note change made? → A: In memory on the first cell, first note of the first non-empty
  track, velocity changed by one; the notes hash must differ and the identity hash must still match (FR-009).
- Q: Which revision are the 40 pins taken from? → A: This branch after the MG-984 part 1 fixes and before any part 2
  edit, built Windows x64 MSVC Release; MG-984's 4 pins passing on that build shows part 1 left outputs unchanged.

### Session 2026-12-07 (amendment window: WSL trial completion)

- Q: Does SC-004 ("added `#include` lines only") forbid the WSL trial fixes (docs/lab/engineering/rounds/round7/
  wsl-trial-2026-12-07.md B2, B3 and the real GCC warnings) that the ledger next_action adds to completion? → A: No.
  SC-004 bounds the header fixes of FR-005. The trial fixes are a separate, recorded class of value-identical source
  edits under the 2026-12-07 amendment: B2 `long long(x)` to `static_cast<long long>(x)` (metric_rhythm.cpp); B3 a raw
  CR byte inside a char literal to the escape `'\r'` (critique_counterfactual.cpp, mgl_theme_follow_check.cpp) and
  CR CR LF line ends normalised to LF in src/mgl/diagnostic.cpp (no `__LINE__` or `assert` there); and fixes for real
  GCC -Wall -Wextra warnings in mg_core (unused function, int-in-bool context, snprintf buffers too small for a
  size_t, an enum switch leaving fields unset). Each leaves every Windows output byte-identical: the 40 note pins,
  the metric goldens and the pin manifest values are unchanged and nothing is re-pinned. GCC
  -Wmissing-field-initializers (omitted members of aggregate initialisers, value-initialised by the language) and the
  libstdc++ std::variant -Wmaybe-uninitialized false positive in mg::Json are not defects and are not changed.
- Q: Does a local WSL compile of the changed files count as a Linux claim under SC-005? → A: No; it is an exploratory
  syntax/warning check of the edited files only. The Linux build, warning state and note identity stay unverified
  until MG-993 (linux-ci).

## Assumptions

- Adding a standard include does not change MSVC's generated code for code that already compiled; the 40 note pins
  and MG-984's 4 pins prove it on the dev fixtures.
- The seam's scored-notes rule (per track, notes in stable onset order; identity = pitch sequence; notes =
  start:duration:pitch:velocity lines; sha256 over the per-track hashes) is the reproduction-rules.md note identity.
- The dev fixture songs are non-registered dev inputs; nothing from out/r6-holdout is read.
- G4, G5b and G7b add part 2 files only; their own tests cover their outputs.
