# Feature Specification: LOC classification, docs-read trace, regex census and dependency graph

**Feature Branch**: `round8/mg-1005-1010-census` (group G2; spec folder `specs/1006-mg-1006-loc-classification-docs-read-trace`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1006 (Round 8, handle F05-b, group G2, wave 1). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §4.2 (what to count), §6
R8F05 and acceptance R8F05-AC01 (LOC classification), R8F05-AC03 (dynamic docs read), R8F05-AC04 (regex census),
R8F05-AC06 (dependency graph). Predecessor MG-1005 (shared CTest listing reader, census rows). Successors that wait
on this feature: MG-1013 (link graph), MG-1018 and MG-1003 (reader list), MG-1023 (error convention), MG-1028 (dead
code), MG-1031 (regex census), MG-1036 (test selection), MG-1053 (documentation count). Planning note
`F05-whole-repo-census.md` on `round8/plan-g1-census` §3-§4 (folded in here).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Does the repository-wide LOC run fail its CTest when a tracked file has no class? → A: Yes. The CTest runs
  `loc-census` on the tracked file list and fails on any `unknown` file, so a new folder gets a reviewed class row in
  the same change; the class table covers every current top-level path.
- Q: How is a file's language chosen for the comment rules? → A: By name: `.c .cc .cpp .cxx .h .hh .hpp .hxx .inl`
  C/C++; `CMakeLists.txt`, `.cmake` CMake; `.py` Python; `.sh .ps1 .yml .yaml .toml .gitignore .gitattributes`
  hash-comment; everything else `text` (no comment rule).
- Q: What is one regex census row: every regex call or every pattern? → A: Every pattern construction (a `std::regex`
  or `std::wregex` object or temporary, a CMake `MATCHES`, `string(REGEX ...)` or `list(FILTER ... REGEX ...)`). Calls
  of `regex_match`/`regex_search`/`regex_replace` on an existing object are counted per file in the summary, not as
  rows, so one pattern is reviewed once.
- Q: What does the dependency-graph CTest need from the host, and what happens where it is missing? → A: The fixture
  comparison needs CMake, Ninja and the C++ compiler of the configured build (the build's own `CMAKE_MAKE_PROGRAM`
  when it is Ninja, else `ninja` on PATH). Where Ninja is missing (or the fixture cannot be configured with the compiler) the test reports `SKIPPED:` and CTest marks
  it skipped (never passed). The repository run of `dep-graph` uses the build's `compile_commands.json`, which exists
  for Ninja and Makefile builds; under the Visual Studio generator it is absent and that part is skipped the same way.
- Q: How does a strace log name its reader, since strace lines carry no program name? → A: Per file: `--strace
  <reader>=<file>`; record-format traces carry the reader in each line (`--trace <file>`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Classified line counts with unknown paths flagged (Priority: P1)

R8F05-AC01: Round 8 reduction claims (documentation under 40 files, dead code, Python closure) need line counts that
a reviewer can reproduce: physical lines, non-blank lines and non-comment lines per tracked file, with every file in a
class (source, test, generated, vendor, docs, spec, config, script) from one reviewed path table. A tracked file that
no table entry covers is reported as `unknown`, never silently counted in a class.

**Why this priority**: every later "smaller" claim depends on a pinned counting rule.

**Independent Test**: small hand-counted fixture files (C++ with line and block comments, a comment marker inside a
string, CMake with `#` and bracket comments, Python, Markdown, blank lines) whose expected physical, non-blank and
non-comment counts were worked out by hand and written in the self-test.

**Acceptance Scenarios**:

1. **Given** a fixture C++ file of 10 physical lines with 2 blank lines, 3 comment-only lines (one inside a block
   comment) and a `//` inside a string literal, **When** the LOC census runs, **Then** it reports physical 10,
   non-blank 8, non-comment 5, matching the hand count.
2. **Given** a tracked file under a path the class table does not cover, **When** the census runs, **Then** the file
   is listed with class `unknown`, the summary counts it, and the run exits 1 (`unclassified path`).
3. **Given** a generated file named in the table, **When** the census runs, **Then** it counts under `generated`, not
   `source` or `docs`, even when it lives in a docs or scripts folder.
4. **Given** the same file list twice, **When** the census runs twice, **Then** outputs are byte-identical.

---

### User Story 2 - Regex census by purpose and worst-case risk (Priority: P1)

R8F05-AC04: every regular expression in tracked C++ and CMake sources is listed with its file, line, pattern (when it
is a literal), engine (C++ standard library or CMake), a worst-case risk class from fixed rules (nested or adjacent
unbounded quantifiers and back-references rank `high`; a single unbounded quantifier `medium`; bounded patterns
`low`; a non-literal pattern `unknown`), and a purpose taken from a reviewed purpose table. Patterns without a
reviewed purpose are `unclassified` and marked for review. The census proposes no deletion and applies no quota.

**Why this priority**: MG-1031 replaces the slow regex redaction; reviewers need the full list ordered by risk first.

**Independent Test**: planted sources with a bounded pattern, a nested-quantifier pattern, a back-reference, a
dynamic pattern, a CMake `MATCHES` and a CMake `string(REGEX ...)`, plus a purpose table entry for one of them.

**Acceptance Scenarios**:

1. **Given** `std::regex r("^[a-z]{1,8}$")` and `std::regex r(R"((a+)+b)")`, **When** the regex census runs,
   **Then** the first is `low` and the second `high`, and `high` rows sort first in the summary list.
2. **Given** a pattern built at run time (`std::regex(prefix + "x")`), **When** the census runs, **Then** the row has
   risk `unknown` and needs review.
3. **Given** a purpose table row for a file and pattern digest, **When** the census runs, **Then** that row carries
   the purpose and is not marked `unclassified`; a purpose row matching no pattern is reported stale (exit 1).
4. **Given** any census, **When** it completes, **Then** no output says "delete" or gives a removal count; timings of
   patterns on long input are recorded as `after the paid window` (no timing sample now).

---

### User Story 3 - Dependency graph and conservative selection (Priority: P2)

R8F05-AC06: a change to a high-fan-in header or to a runtime resource must map to the compile units, targets and
tests it affects, and a path the graph does not know must select the full gate. The graph comes from the build's
compile command list (units, include directories, object outputs) plus a static `#include` scan, and from the test
census (MG-1005) for runtime resources that tests name. A controlled fixture project compares the prediction with the
rebuild the build tool actually plans after touching the header.

**Why this priority**: MG-1013 and MG-1036 build test selection on this graph; an unsound graph would hide failures.

**Independent Test**: planted compile command list and sources with a header included by two of three units, a test
census naming a resource file, and a changed path list; plus the fixture project rebuild comparison.

**Acceptance Scenarios**:

1. **Given** header `h.h` included directly or indirectly by units `a.cpp` and `b.cpp` but not `c.cpp`, **When**
   `--changed h.h` is queried, **Then** the affected units are exactly `a.cpp` and `b.cpp` with their targets.
2. **Given** a resource file named by one test in the census, **When** it is the changed path, **Then** that test is
   affected and the verdict is `selected`.
3. **Given** a changed path that is neither a unit, a resolved header nor a named resource (for example a CMake file
   or a new file), **When** queried, **Then** the verdict is `full-gate` with the reason `unknown edge <path>`.
4. **Given** a changed unit of a product library (not a test program), **When** queried, **Then** the verdict is
   `full-gate` (`product target <name>`), because tests reaching the library are not mapped one by one yet.
5. **Given** the fixture project built once and its header touched, **When** the driver asks the build tool for the
   planned rebuild without running it, **Then** the planned object set equals the predicted affected units.

---

### User Story 4 - Dynamic docs reads come from a trace, not from search (Priority: P2)

R8F05-AC03: a program may read a documentation path that it builds at run time, so a text search of its sources can
miss the edge. The read-trace check reads a trace of files actually opened (the opt-in `MG_TRACE_READS=<file>` record
format, one `<reader>\t<path>` line per open, or a Linux `strace` log) and lists each read under `docs/` or `specs/`
with its reader, marking `dynamic-only` when the reader's own sources do not contain the path text. A reader with no
trace is reported `not traced`, never "reads nothing".

**Why this priority**: MG-1003, MG-1018 and MG-1053 must not declare a reader list complete from grep alone.

**Independent Test**: a fixture program that assembles a docs path at run time from the project root, reads it and
records the read under `MG_TRACE_READS`, plus planted strace and record-format traces.

**Acceptance Scenarios**:

1. **Given** the fixture program run with `MG_TRACE_READS` set, **When** the read-trace check runs on its trace with
   the fixture source as the reader's source, **Then** the docs read is listed and marked `dynamic-only` (the path
   string is absent from the source).
2. **Given** a reader listed with `--reader <name>=<src>` with no line in the trace, **When** the check runs, **Then** it is
   reported `not traced` and the summary does not count it as having zero reads.
3. **Given** a strace log with `openat(AT_FDCWD, "<root>/docs/x.md", O_RDONLY) = 3` and a failed open `= -1 ENOENT`,
   **When** the check runs, **Then** the successful read is listed and the failed one is listed as `attempted`.
4. **Given** a trace line for a path below `out/r6-holdout` or outside the checkout, **When** the check runs, **Then**
   the path is shown only as `<outside>` or `<excluded>`, never printed.

### Edge Cases

- A file that is not UTF-8 or has CRLF line ends: lines are counted on LF; a lone CR is not a line end; bytes are
  counted, not decoded.
- An unterminated block comment runs to the end of the file (counted as comment); the summary notes it.
- A C++ raw string literal containing `//` or `/*` is code, not comment.
- A regex pattern split across adjacent string literals is joined before classification.
- `#include` of a file that cannot be resolved against the unit's include directories is an `unresolved-include`
  edge; a change to an unresolved name selects the full gate.
- Header cycles terminate (visited set).
- Headers that resolve into the build tree (configured or generated) are graph nodes like any header; a change to
  them is not a source edit and, when queried, follows the same rules.
- An empty trace file is valid (every reader `not traced`); a malformed trace line is an input error (exit 2).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check loc-census` MUST count, for each tracked file (the CTest driver's `git ls-files` list),
  physical lines (LF count, plus one for a final line without LF), non-blank lines (some non-whitespace byte) and
  non-comment lines (non-blank lines with a byte outside comments), using comment rules per language: C/C++ (`//`,
  `/* */`, string and character literals including raw strings respected), CMake (`#`, `#[[ ]]`/`#[=[ ]=]`), and
  `#` outside quotes for the hash-comment group (Python and the other names in Clarifications); `text` files have no
  comment rule (non-comment = non-blank).
- **FR-002**: Each file MUST get exactly one class from the committed class table (longest matching path prefix or
  exact path wins; classes `source`, `test`, `generated`, `vendor`, `docs`, `spec`, `config`, `script`); a file with
  no match is `unknown`, listed and reported as a defect (exit 1).
- **FR-003**: The LOC census MUST write a per-file TSV (path, class, language, physical, nonblank, noncomment) and a
  summary per class and per language with totals, sorted, deterministic.
- **FR-004**: `mg_repo_check regex-census` MUST list every `std::regex`/`std::wregex` construction
  (one row per pattern; `regex_match`/`regex_search`/`regex_replace` calls are counted per file in the summary) in
  tracked C/C++ files, and every CMake `MATCHES`,
  `string(REGEX ...)` and `list(FILTER ... REGEX ...)` in tracked CMake files, with file, line, engine, pattern
  literal (adjacent literals joined) or `<dynamic>`, pattern digest, risk class (rules in US2) and purpose.
- **FR-005**: Purposes MUST come only from the committed purpose table (`file`, pattern digest, purpose, reviewer);
  unmatched patterns are `unclassified` (needs review); a table row matching no pattern is a stale defect (exit 1).
  One purpose row covers every occurrence of the same pattern digest in that file (each occurrence stays its own
  row).
- **FR-006**: The regex census MUST NOT propose deletion or a count target, and MUST record long-input timing as
  `after the paid window`.
- **FR-007**: `mg_repo_check dep-graph` MUST build unit→include edges from a compile command list
  (`compile_commands.json`: file, include directories from `-I`/`/I`/`-isystem`, object output) and a static scan of
  `#include "..."` and `#include <...>` lines resolved against the including file's folder and the unit's include
  directories, transitively.
- **FR-008**: The target of a unit MUST be read from its object output (`CMakeFiles/<target>.dir/`); a test program
  target maps to the census rows whose runner is `<host> <target>` (MG-1005 runner key).
- **FR-009**: For `--changed <path>` (repeatable) the graph MUST report affected units, targets and tests and one
  verdict: `selected` when every changed path resolves to test program units, headers reaching only those, or
  census-named resources; otherwise `full-gate` with each reason (`unknown edge` for a path that is new, deleted, renamed, a CMake or other
  build file, or a resource no census row names; `unresolved include`; `product target`).
- **FR-010**: The graph MUST write a snapshot (edges TSV with a digest) so a later run can be compared.
- **FR-011**: A CTest driver MUST configure and build a three-unit fixture project with the Ninja generator (skipped, never passed, with
  `SKIPPED: no ninja` where Ninja is absent, or `SKIPPED: no compiler` where the fixture cannot be configured with the build's C++ compiler), touch its
  shared header, ask Ninja for the planned rebuild without running it (`-n`), and require the planned objects to
  equal the graph's affected units.
- **FR-012**: `mg_repo_check read-trace` MUST read traces in the record format (`--trace <file>`, lines `<reader>\t<absolute path>[\t<status>]`)
  and the strace `open`/`openat` format (`--strace <reader>=<file>`), list reads under `docs/` and `specs/` per reader with `ok` or `attempted`,
  mark `dynamic-only` when the reader's source files (`--reader <name>=<src>[;<src>...]`) contain neither the read's
  checkout-relative path nor its file name, and report listed readers without a trace line as `not traced`.
- **FR-013**: Read-trace output MUST never print a path outside the checkout (`<outside>`) or below an excluded name
  (`r6-holdout*`, root `out`, `.git`, `.claude`) (`<excluded>`).
- **FR-014**: A fixture program (test only) MUST build a docs path at run time from the project root, read it and
  append its own read to `MG_TRACE_READS` when that variable is set; it reads nothing else under `docs/`.
- **FR-015**: Each check MUST have planted self-test cases for every scenario above and CTest registrations in the
  G2 batch file; checks start no process (the drivers do).
- **FR-016**: All outputs MUST be deterministic and use root-relative paths.

### Key Entities

- **Class table** (`tests/governance/r8/loc-classes.tsv`): `prefix-or-path<TAB>class<TAB>note`, reviewed data.
- **LOC row**: path, class, language, physical, nonblank, noncomment.
- **Regex row**: file, line, engine, pattern, digest (12 hex of sha256 of the pattern), risk, purpose, review mark.
- **Purpose table** (`tests/governance/r8/regex-purposes.tsv`): file, digest, purpose, reviewer.
- **Graph snapshot**: unit, target, include edges; resource edges from the census; digest.
- **Trace record**: reader, path, status.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Hand-counted fixture files give exactly the expected physical, non-blank and non-comment counts (100%
  of planted cases).
- **SC-002**: On the repository's own tracked files, every file has a class or is reported `unknown`; the sum of
  per-class physical lines equals the total.
- **SC-003**: Every regex call site in the planted sources is listed with the expected risk class; no output contains
  a deletion proposal.
- **SC-004**: On the fixture project, the planned rebuild after touching the header equals the predicted affected
  units (no missing and no extra unit); every unknown path selects the full gate.
- **SC-005**: The fixture program's runtime-built docs read is found by the trace and marked `dynamic-only`; no reader
  without a trace is reported as reading nothing.
- **SC-006**: No output contains an absolute checkout path or a path below an excluded name.

## Assumptions

- The product-side recording seam (`MG_TRACE_READS` in the shared file-open helper of src/) belongs to the F08 I/O
  feature (MG-1025, shared file S12); until it lands, real-tree traces come from Linux `strace` runs or from programs
  that adopt the record format. This feature delivers the trace reader, the format and the fixture proof.
- Representative timings of risky patterns on long input are taken after the paid window (Sat Dec 12 23:59 EST);
  the census records `after the paid window`.
- The class table and purpose table start with rows the feature agent can justify from the tree; every row is a
  review item (Q-R8-2 second reviewer for uncertain rows); unknown stays unknown.
- The dependency graph's test mapping covers test program targets only; product library changes select the full
  gate until MG-1036 maps them.
