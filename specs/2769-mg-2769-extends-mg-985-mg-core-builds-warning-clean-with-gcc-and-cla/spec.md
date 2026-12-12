# Feature Specification: Warning-clean core on GCC and Clang, order guard and note-identity receipts

**Feature Branch**: `specs/checkers-3444-2769` (spec only; ledger id MG-2769)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-2769: mg_core builds warning-clean with GCC and Clang, guard against unspecified order
in mg_core, and cross-platform note-identity receipts. Rule-8 addition to the passed MG-985; acceptance AC-1..AC-3 from
.autonomy/ledger.json."

## Background

MG-985 made mg_core portable by review and pinned 40 note hashes (20 cells of song, seed and engine arm). It could not
claim three things, and the full review of 2026-12-12 listed them as residuals:

- AC-1: the finite fixture set does not prove that every place whose order the standard library leaves open is gone.
- AC-2: the Linux pass of the pinned hashes was not claimed, and the build was never shown to be warning-clean.
- AC-3: one build's hash comparison is not a cross-platform comparison; that needs a receipt from each build.

Measured state on 2026-12-12 (linux-ci run 49010571320, GCC, commit db4cb7b6b, build job green): `core.r7_note_identity`
passes on Linux. The core library (mg_core and its units) still prints 273 distinct warnings: 265 say that an
initializer leaves later members to their defaults, 6 that a formatted number could be cut, 1 that a write could pass
the end of a buffer and 1 that a value may be used before it is set. macOS already builds with warnings as errors. The scanned core folders hold 194 uses of an
unstable ordering function and 4 files that use an unordered container.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible lead decisions; nobody was asked).

- Q: Does "warning-clean" cover the whole repository or the core library? → A: The core library (mg_core, its units and
  the platform layer), as the ledger title says. Tests and tools keep their warnings (about 2,400, most of them the
  initializer idiom FR-002 also removes there).
- Q: Are the 265 initializer warnings fixed at each site or switched off? → A: Switched off for GCC, as already decided
  for Clang (docs/lab/macos.md MAC-WARN-001): the language defines the omitted members' values.
- Q: Does the guard forbid unstable sorts outright? → A: No. Most sites sort plain values or unique keys. A reviewed
  list with one reason per site keeps Windows bytes unchanged and makes every new site a visible decision.
- Q: What happens to a site found to have a real tie? → A: It becomes an order-keeping sort only when the Windows pins
  and goldens stay equal; otherwise it is listed `open-tie` with a follow-up id that the lead allocates (MG-985 rule).
- Q: Where are receipts of three separate CI workflows compared? → A: By one command a developer runs on downloaded
  artifacts of one commit; the output is committed as evidence. No workflow waits for another.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new warning in the core stops the Linux build (Priority: P1) [AC-2]

A developer adds core code that GCC warns about. The Linux CI build fails on that line instead of adding one more
warning to thousands nobody reads.

**Why this priority**: only a clean build that stays clean meets "warning-clean"; today real warnings are hidden.

**Independent Test**: the Linux CI build job with core warnings as errors, plus a planted warning shown to fail.

**Acceptance Scenarios**:

1. **Given** the core library sources, **When** the Linux CI job builds them with GCC, **Then** the core library prints
   0 warnings and the build passes with core warnings treated as errors.
2. **Given** a core source with a planted unused function, **When** the same settings compile it, **Then** the compile
   fails and names the file.
3. **Given** the 8 distinct other warning sites, **When** they are fixed, **Then** the 40 note pins and every golden
   file stay unchanged on Windows.

---

### User Story 2 - A new unspecified-order site is named by a test (Priority: P1) [AC-1]

A developer adds an unstable sort or walks an unordered container in the core. A test names the file and line until
the site is made order-safe or gets a reviewed reason in the order-site list.

**Why this priority**: it covers every site in the scanned folders, not only the ones the 5 fixture songs reach.

**Independent Test**: CTest `core.unspecified_order` (planted texts first, then the core folders).

**Acceptance Scenarios**:

1. **Given** the reviewed list, **When** the test scans the core folders, **Then** every site is listed with one of the
   allowed reasons and the test passes.
2. **Given** a planted source with an unlisted unstable sort and one with an unordered container, **When** the test
   runs, **Then** it reports each with file, line and the function or container name.
3. **Given** a list row whose site no longer exists, **When** the test runs, **Then** it fails and names the stale row.

---

### User Story 3 - Two builds prove the same notes (Priority: P2) [AC-2, AC-3]

A reviewer has one receipt per platform build of the same commit. Comparing them shows that Windows, Linux and macOS
gave the same 40 hashes, or names the cell that differs.

**Why this priority**: it turns three separate test passes into one stated comparison with evidence.

**Independent Test**: CTest `core.note_identity_receipts` on planted receipts; then one real comparison at one commit.

**Acceptance Scenarios**:

1. **Given** receipts of two different platforms at the same commit with equal hashes, **When** they are compared,
   **Then** the result is "same" with the platforms, compilers, commit and 40 of 40 equal hashes.
2. **Given** a receipt with one changed hash, **When** they are compared, **Then** the comparison fails naming the cell
   and the hash kind.
3. **Given** two receipts of the same platform, of different commits, or a single receipt, **When** they are compared,
   **Then** the comparison refuses with the reason and never reports "same".
4. **Given** the CI runs of one commit on main, **When** the three receipts are compared, **Then** the output is kept
   as this feature's evidence.

### Edge Cases

- A site with real ties that reaches notes: use an order-keeping sort when the Windows pins stay equal; otherwise list
  it as `open-tie` and report it for its own feature (the MG-985 rule: a pin is never changed).
- A compiler version that warns where today's does not: the Linux job fails and the new site is fixed; local builds
  without the setting are not affected.
- A site in a comment or string literal is not reported.
- Two identical source lines in one file count as two sites; the list row states the count.
- A CI job of one platform failed: no comparison is claimed for that commit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core library (mg_core, its units and the platform layer) MUST compile with 0 warnings under GCC at
  the project's warning level, and the Linux presets MUST treat its warnings as errors.
- **FR-002**: The warning about initializers that leave later members to their defaults MUST be switched off for GCC as
  it already is for Clang, with the same written reason; no other warning is switched off for the core.
- **FR-003**: The 8 other warning sites in the core (6 cut-number, 1 write-past-end, 1 value used before set) MUST be fixed in the source with
  unchanged output.
- **FR-004**: Warnings outside the core library MUST stay non-fatal on Linux (out of scope here).
- **FR-005**: A test MUST report every use of `std::sort`, `std::partial_sort`, `std::nth_element`, the
  `std::ranges` forms of these, `std::priority_queue`, the heap functions and any `std::unordered_*` container in the
  MG-984 and MG-985 core folders that is not in the order-site list.
- **FR-006**: Each list row MUST hold the file, the trimmed source line, the count and one reason: `values` (elements
  that compare equal are the same value), `total` (the comparison never ties), `not-output` (the order never reaches
  notes, files or reported values) or `open-tie` (a known tie with the id of its follow-up).
- **FR-007**: A malformed row, an unknown reason, an `open-tie` row without an id and a stale row MUST fail the test.
- **FR-008**: `core.r7_note_identity` MUST write a receipt with the platform, compiler name and version, source commit
  and the 40 computed hashes, also when a hash differs from its pin; the pins stay one table used on every platform,
  and the verdict rule stays as it is.
- **FR-009**: A comparison command MUST accept two or more receipts and report "same" only when all 40 hashes are
  equal, the commits are equal and at least two platforms differ; otherwise it fails with the reason.
- **FR-010**: The three CI workflows MUST keep the receipt as a run artifact.
- **FR-011**: The evidence MUST contain one real comparison of Windows, Linux and macOS receipts at one commit; until
  it exists the feature states the comparison as pending.
- **FR-012**: Windows Release outputs MUST stay byte-identical (note pins, goldens, pin manifest values unchanged).

### Key Entities

- **Order site**: one use of an order-unspecified function or container: file, line text, count, reason.
- **Receipt**: platform, compiler, commit and 40 rows of cell, hash kind and hash.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The core library prints 0 warnings in the Linux CI build (273 distinct on 2026-12-12).
- **SC-002**: 100% of the sites found in the core folders (194 ordering uses and 4 unordered-container files measured on 2026-12-12) carry a reviewed reason; each
  planted site is reported.
- **SC-003**: One commit has receipts from 3 platforms with 40 of 40 equal hashes, or each differing cell is named.
- **SC-004**: 0 pinned hashes and 0 golden files change.

## Assumptions

- Clang is covered by the macOS job, which already treats warnings as errors; the Linux Clang preset gets the same
  setting but is not built by CI and stays stated as unverified.
- The existing pins are the only expected hashes on every platform; no platform gets its own pin set.
- Reading CI artifacts needs the GitHub command-line tool the project already uses; the product gains no network use.
- The list is a review record, not a proof: a wrong reason can still hide a tie. The spec says so instead of claiming
  that all unspecified order is removed.
