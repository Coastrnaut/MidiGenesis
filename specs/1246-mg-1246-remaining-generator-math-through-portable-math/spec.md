# Feature Specification: Remaining generator math through portable_math

**Feature Branch**: `feat/mg-1246-1283-portability-export` (group G-G)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1246 (source group PG-22; keys P3-08, CX015-0544, codex-wave-010:249). Remaining generator trig/log/sqrt
calls (contour wave, phrase arc, expression arch, catalog sequences, math and spectral engines) go through
core/portable_math so cross-platform census hashes stay identical. Nearest: MG-985 (pass), RP-179 C20 portable_math.

## Clarifications

### Session 2026-12-12

Autonomous run (lead standing rule, CLAUDE.md "Work autonomously"): each question resolved with the recommended default.

- Q: Which X8 contour_wave census inputs does the new census pin? → A: `midigenesis generate --preset P --seed S --strategy lead=contour_wave` for 3 presets (progressive_trance, synthwave, ambient) x seeds 1-3 (9 outputs), with the preset's default form, hashes in `tests/fixtures/x8_census/contour_wave_v1.tsv`, written and checked like the X1 census.
- Q: If replacing a direct call moves a Windows hash, what happens? → A: The hash change is versioned (new table version with its reason, pins manifest regenerated in the same commit) and reported; frozen evidence and registration files are never rewritten. If a frozen record would move, that call is left out and listed as a follow-up instead.
- Q: Which call forms does the governance check match? → A: `sin`, `cos`, `tan`, `log`, `log2`, `log10`, `sqrt` called as `std::name(`, `::name(` or bare `name(` (not preceded by a letter, digit, `_`, `.` or `pmath::`), outside comments; in `src/generators/**` and `src/orchestration/specialists/**` (.cpp and .h).
- Q: Are `exp`/`pow` converted? → A: No; out of scope (acceptance names sin/cos/log/sqrt), listed in the spec and in the check's header as a follow-up.
- Q: How is base-2 logarithm made portable? → A: Exact for powers of two (exponent from frexp); otherwise the portable natural logarithm times the binary64 constant 1/ln 2, a fixed evaluation order, so the bits are the same on every platform.

### Session 2026-12-23

- Q: Does the research record say why exp and pow are left out? → A: (reader acac, determinism.md CHK008) yes; research.md now holds the decision that exp and pow stay direct calls in MG-1246 and are a follow-up.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same seed, same song on every platform (Priority: P1)

A person (or a research census) generates a song with a fixed seed on Windows, Linux and macOS and gets the same MIDI
bytes on all three, including songs whose engines use sine, cosine, logarithm or square-root shapes (contour wave,
phrase arc, expression arch, catalog sequence and math engines, spectral engines).

**Why this priority**: "Same seed, same song" is the determinism claim the X1 census pins; a last-bit difference in a
C library sine or logarithm can move a note at an exact rounding tie on another platform.

**Independent Test**: Run the X1 census and the new X8 contour_wave census on Windows, Linux and macOS CI; every hash
equals the committed table.

**Acceptance Scenarios**:

1. **Given** the committed X1 census table, **When** the census runs on the Windows, Linux and macOS CI, **Then** all
   132 output hashes equal the table on each platform.
2. **Given** a committed X8 contour_wave census table (contour_wave lead over fixed presets and seeds), **When** it runs
   on the three CIs, **Then** every hash equals the table.
3. **Given** the change, **When** the Windows X1 census and the golden tests run, **Then** they pass against the tables
   committed before the change (Windows outputs byte-identical), or any moved hash is written to a new versioned table
   with a recorded reason.

---

### User Story 2 - A new platform-dependent call is caught (Priority: P2)

A developer who adds a direct standard-library sine, cosine, logarithm or square-root call to a generator or a
specialist gets a failing governance check that names the file and line.

**Why this priority**: Keeps the property from eroding after this change.

**Independent Test**: The governance check passes on the tree; on a planted copy with one direct `std::sin` it fails
and names the planted file and line.

**Acceptance Scenarios**:

1. **Given** the tree after this change, **When** the governance check runs, **Then** it reports no direct call.
2. **Given** a planted source with one `std::sin(` call under the generator folder, **When** the check runs on it,
   **Then** it fails and lists that file and line.

### Edge Cases

- Calls written without the `std::` prefix (`sin(`, `::log(`) count as direct calls too.
- Words that only contain the names (`sinc`, `logistic`, `pmath::sin`, `cosine` in comments or strings) are not calls.
- `std::sqrt` is correctly rounded by IEEE 754 and therefore already portable; it still goes through the portable
  module so the rule has no exceptions, and its results are bit-identical to before.
- Exponential and power functions (`exp`, `pow`) are outside this feature's scope (the acceptance names
  sin/cos/log/sqrt); they are listed as a follow-up, not silently claimed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every sine, cosine, tangent, natural, base-2 and base-10 logarithm and square-root call in the generator
  sources and the orchestration specialists MUST use the portable math module instead of the platform math library.
- **FR-002**: The portable math module MUST offer base-2 logarithm and square root besides its existing sine, cosine and
  logarithm, with deterministic results on every conforming binary64 platform; the base-2 logarithm of an exact power
  of two MUST be exact.
- **FR-003**: A governance check MUST list every remaining direct call of those functions in the two source folders
  (file and line) and fail when any is found; a planted negative case MUST prove it fails.
- **FR-004**: An X8 contour_wave census MUST pin the MIDI hashes of contour_wave songs over fixed presets and seeds in a
  committed, versioned table and run in CTest on every platform's CI.
- **FR-005**: The Windows X1 census, the golden tests and every other committed output pin MUST stay unchanged, unless a
  moved hash is written to a new versioned table with its reason in the same change.
- **FR-006**: The generator core MUST stay free of Qt and network code.

### Key Entities

- **Portable math module**: the deterministic sine, cosine and logarithm functions (RP-179 C20), extended here.
- **Direct-call check**: governance test over the generator and specialist sources.
- **X8 contour_wave census table**: committed hash table, one row per preset and seed.

## Success Criteria *(mandatory)*

- **SC-001**: 0 direct sin/cos/tan/log/log2/log10/sqrt calls remain in the two folders (governance check passes; the
  planted case fails with 1 finding).
- **SC-002**: The X1 census (132 outputs) and the X8 contour_wave census pass on Windows, Linux and macOS CI.
- **SC-003**: 0 Windows output hashes change in the X1 census and the golden tests, or each changed table is versioned
  with a reason.

## Assumptions

- The CIs of all three platforms already run the X1 census (`regression.x1_census`); the X8 census joins the same
  suite. The CI run on the pushed branch is the cross-platform evidence (no gate needed for that part).
- The portable functions' documented error (about 1 ulp) never changes a rounded MIDI value except at an exact tie; the
  Windows census decides whether any value moved.
- `exp` and `pow` remain direct calls for now (out of scope; follow-up note).
