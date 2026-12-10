# Feature Specification: Explicit error convention, one exit-code table and no-throw helpers

**Feature Branch**: `round8/mg-1023-1027-errors-helpers` (group G6; spec folder
`specs/1023-mg-1023-explicit-error-convention-exit-code`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1023 (Round 8, handle F08-1, group G6, wave 1b). Plan entry "MG-1023 — F08-1" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §6 R8F08 (supports
R8F08-AC01..AC06; decision rows 12B, B05, L05). Planning note `F08-shared-utilities.md` on `round8/plan-f07-f08`
(§2.1, §2.3 "Errors and exit codes" and "Strings", §3.2, §9 Q4/Q5), folded in here and not copied to permanent docs.
Predecessor MG-1006 (G2 census: caller map); implementation starts only after the lead reports MG-1006 done.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Does the registry replace the existing domain error codes (for example `midi.truncated`, `ws.service.stale`)? →
  A: No. The registry lists only the shared-helper families `io`, `json` and `proc`; existing domain codes stay valid
  and unregistered. The family test works on any code; the boundary mappings treat an unregistered code as internal.
- Q: How is the exit-table agreement checked: at compile time or by a test? → A: Both where possible: constants in
  headers are checked at compile time against the canonical table, and one CTest unit test compares the run-time
  tables (studio, legacy, workspace, MGL classes, evidence help table) number by number, with planted-mismatch cases
  that must fail.
- Q: Does the evidence tool's printed exit-code text (help output) change to the canonical wording? → A: No. Only
  numbers and meaning keys are checked; each binary keeps its own one-line wording, so no help or catalog output
  changes.
- Q: Which callers move to the shared string helpers in this feature? → A: Only copies in `src/` outside RC1 paths
  whose behaviour is byte-identical by review, listed in the plan; no move in `tools/evidence`, `tools/ledger`,
  `tools/repo_check` or tests. Further moves follow the MG-1006 caller map in later features.
- Q: Where does the string helper live so that `mg_ledger` (no core library) can include it? → A: In the platform
  layer that `mg_ledger` already links (Qt-free, no core dependency); the core library sees it through its existing
  link. Exact files are fixed in the plan.

## User Scenarios & Testing *(mandatory)*

The users of this feature are the engineers and agents who write and review MidiGenesis code (Round 8 features
MG-1024..MG-1027 first), and the scripts, CTest drivers and people that read the exit codes of the command-line
tools.

### User Story 1 - One shared error vocabulary for helpers (Priority: P1)

A developer writing a shared helper (JSON, file I/O, hashing, process runner) needs one stable set of error codes and a
few small helpers to build and inspect errors, so every helper reports failure the same way: a typed result with a
dotted stable code and a message that names the path or field. Today each subsystem invents its own spelling, some
helpers throw, some return `false` and some return an empty string on failure.

**Why this priority**: MG-1024..MG-1027 all report errors through this vocabulary; it must exist first.

**Independent Test**: a unit test builds errors with each registered code, checks the prefix test, the path context
format and the fallback helper against hand-written expected values, and checks that every registered code is unique
and well formed.

**Acceptance Scenarios**:

1. **Given** the registry, **When** a test lists every registered code, **Then** each code has the form
   `<family>.<detail>` in lower-case ASCII letters, digits and `_`, belongs to one registered family (`io`, `json`,
   `proc`) and appears once. Existing domain codes (for example `midi.truncated`) are not in the registry and stay
  valid.
2. **Given** an error with code `io.not_found`, **When** a caller asks whether it is in family `io`, **Then** the
   answer is yes; for family `i` or `io.not` the answer is no.
3. **Given** an error with message `cannot open` and a path `C:/x/song.mid`, **When** path context is added, **Then**
   the message is exactly `cannot open: C:/x/song.mid` and the code is unchanged.
4. **Given** a failed result and a fallback value, **When** the caller asks for the value or the fallback, **Then** it
   receives the fallback without any exception; for a successful result it receives the value.

---

### User Story 2 - One exit-code table that every binary agrees with (Priority: P1)

Scripts, CTest drivers and people read the exit code of `studio`, `midigenesis`, `midigenesis_ws`, `mg_evidence` and
the MGL commands. The same number must mean the same thing in every binary. Today the canonical table lives in the
studio CLI, and four other places define their own subsets by hand with nothing checking that they agree.
`mg_repo_check` uses a different meaning on purpose (1 = defects found, 2 = error), which CTest relies on.

**Why this priority**: a silently diverging subset table changes what a failed run means to every script that reads
it; the check must exist before later features add codes.

**Independent Test**: a check compares every subset table (workspace CLI, evidence tool, parameter parser, MGL exit
classes, legacy CLI table) with the canonical table, number by number, and a planted mismatch makes it fail.

**Acceptance Scenarios**:

1. **Given** the canonical table (0 ok, 1 internal, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused,
   8 consent_required, 9 budget, 10 provider_failure), **When** the agreement check runs, **Then** every number used by
   each subset table is in the canonical table and carries the same meaning key.
2. **Given** a subset table that is planted with a wrong number for a key (for example usage = 3), **When** the
   agreement check is built or run, **Then** it fails and names the table and the key.
3. **Given** the repository checker, **When** a reader looks up its exit codes, **Then** they are named in one place
   with the documented meaning 0 ok, 1 defects, 2 error, and the agreement check treats it as a separate, documented
   table rather than a defect.
4. **Given** every existing exit-code and catalog test, **When** they run after this feature, **Then** they pass
   unchanged and the `studio` catalog output is byte-identical.

---

### User Story 3 - Each tool boundary maps errors to exit codes in one place (Priority: P2)

A developer adding a helper call inside `mg_evidence` or `mg_repo_check` needs one named function per tool that turns a
helper error (by family and code) into that tool's exit code and error envelope code, instead of choosing a number at
each call site.

**Why this priority**: MG-1024..MG-1027 move tool callers onto the new helpers; without one mapping each move would
choose exit codes ad hoc.

**Independent Test**: a unit test feeds each registered code to each boundary mapping and compares the exit code with a
hand-written table.

**Acceptance Scenarios**:

1. **Given** the evidence tool mapping, **When** it receives `io.not_found`, `io.read`, `io.write` or `io.rename`,
   **Then** it returns exit 3 (io); for `json.*` it returns 5 (validation); for `proc.*` it returns 1 (internal); an
   unregistered code returns 1 (internal), never 0.
2. **Given** the repository checker mapping, **When** it receives any helper error, **Then** it returns exit 2 (error),
   never 1 (defects) and never 0.
3. **Given** the existing command handlers of both tools, **When** this feature lands, **Then** no existing throw site,
   exit code or error envelope changes (the mapping is used by new calls only).

---

### User Story 4 - Small shared string helpers (Priority: P2)

A developer needs ASCII lower-casing, trimming, splitting, joining, replacing and CRLF-to-LF conversion without writing
another local copy (about 68 lower-case, 17 trim, 36 join and 30 replace-all copies exist today). The helpers must be
usable by the Qt-free core and by `mg_ledger`, which does not link the core library.

**Why this priority**: it removes the commonest duplicates, but nothing in MG-1024..1027 is blocked without it.

**Independent Test**: a unit test checks each helper on hand-written inputs, including empty input, non-ASCII bytes,
empty separators and lone carriage returns.

**Acceptance Scenarios**:

1. **Given** the bytes `"AbC\xC3\x89"`, **When** they are ASCII-lower-cased, **Then** the result is `"abc\xC3\x89"`
   (bytes 0x80..0xFF unchanged).
2. **Given** `" \t\r\n x y \f\v"`, **When** trimmed, **Then** the result is `"x y"`.
3. **Given** `"a,,b,"` and separator `,`, **When** split, **Then** the result is `["a", "", "b", ""]`; joining it
   with `,` gives back `"a,,b,"`.
4. **Given** `"aXbX"` with needle `X` and replacement `YY`, **When** replaced, **Then** the result is `"aYYbYY"`; an
   empty needle returns the input unchanged.
5. **Given** `"a\r\nb\rc\n"`, **When** CRLF is converted, **Then** the result is `"a\nb\rc\n"` (a lone CR stays).
6. **Given** a product or tool caller whose local copy behaves byte-identically, **When** it is moved to the shared
   helper, **Then** its existing tests pass unchanged and its outputs are byte-identical.

### Edge Cases

- A helper error message must never contain a secret: the context helpers accept only a path or a field name, never a
  value read from a file, the environment or a credential store.
- A code outside the registry given to a boundary mapping maps to the internal-error exit (1 for the evidence tool,
  2 for the repository checker), never to success.
- Python-style `splitlines` (used by the repository checker to reproduce Python output) is a different rule; it is not
  replaced by the plain line split and keeps its own named helper.
- Exit code 6 means "export" in the studio table and "generation" in the MGL exit classes; the meaning key is the same
  number and the same class (output could not be produced), and the agreement check records that the MGL name is an
  alias of key `export`.
- Splitting an empty string gives one empty field (`[""]`), matching the common local copies; joining an empty list
  gives `""`.
- Frozen-build and RC1 paths (`mg_evidence_poll`, `real_validation`, registered-run rules) are not edited; a moved
  caller inside them is out of scope until the paid window closes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide one registry of helper error codes in a Qt-free core header, grouped by family:
  `io` (`io.not_found`, `io.too_large`, `io.read`, `io.write`, `io.rename`), `json` (`json.duplicate_key`,
  `json.int_range`, `json.utf8`) and `proc` (`proc.start`, `proc.timeout`, `proc.output_cap`). Later features add codes
  to it only by appending.
- **FR-002**: Every registered code MUST match `<family>.<detail>`, where each of the two segments starts with a
  lower-case ASCII letter and continues with lower-case ASCII letters, digits and `_`; it MUST be unique, and its family MUST be registered; a unit test enforces this.
- **FR-003**: The registry header MUST offer no-throw helpers: make an error from a registered code and message; test
  whether an error belongs to a family (whole first segment only); add path or field context to a message in the
  fixed form `<message>: <context>` (just `<context>` when the message is empty; the code is never changed); return a result's value or a fallback. None of them may throw.
- **FR-004**: The convention MUST be written once, in the registry header's comment: new helpers return a typed result
  with a registered code; they never throw, never return `false` or an empty string to mean failure; messages name the
  path or field and never contain secrets; exceptions remain only at command boundaries that already use them
  (`mg_evidence`, `mg_ledger`, `mg_repo_check` checks).
- **FR-005**: The canonical exit-code table (0..10 with the meaning keys of User Story 2) MUST be defined once in a
  Qt-free core header, and the studio table, the legacy and workspace tables, the workspace CLI constants, the evidence
  tool constants, the parameter parser constants and the MGL exit classes MUST either refer to it or be checked
  against it number by number.
- **FR-006**: An agreement check (compile-time for header constants, one unit test for run-time tables; printed
  wording is not compared) MUST fail, naming the table and key, when any subset table uses a number that is not in
  the canonical table or gives a number a different meaning key; a planted mismatch case proves it.
- **FR-007**: The repository checker's exit codes (0 ok, 1 defects, 2 error) MUST be named in one place with a comment
  saying why they differ, and the agreement check MUST list it as a separate documented table.
- **FR-008**: `mg_evidence` and `mg_repo_check` MUST each have one named mapping from a helper error to an exit code.
  For `mg_evidence` it also gives the envelope code, following the existing `evidence.<class>.<detail>` codes:
  `io.<detail>` -> exit 3, `evidence.io.<detail>`; `json.*` -> exit 5, `evidence.validation.json`; `proc.*` -> exit 1,
  `evidence.internal.proc`; any other code -> exit 1, `evidence.internal.unmapped`; the envelope message is
  `<helper code>: <helper message>`. For `mg_repo_check` every helper error maps to exit 2 (error). No code maps to 0,
  and no helper error maps to repo_check's 1 (defects).
- **FR-009**: The project MUST provide Qt-free string helpers usable without the core library: ASCII lower-case, trim
  (space, tab, LF, CR, FF, VT), split on one character (empty fields kept), join, replace-all (empty needle returns
  the input), CRLF-to-LF (lone CR kept); every helper returns an empty result for empty input except split, which
  returns one empty field; prefix and suffix tests taken from the standard library.
- **FR-010**: Local copies in `src/` (outside RC1 paths) MAY be replaced by the shared string helpers only where a
  reviewer confirms byte-identical behaviour (same characters affected, no locale dependence beyond the "C" locale
  the product runs in, same result on empty input) and the caller's existing tests pass unchanged; the replaced call sites
  are listed in the plan. Copies in tests, `tools/evidence`, `tools/ledger` (shared file order S2) and
  `tools/repo_check` are not edited by this feature.
- **FR-011**: No existing exit code, error code string, error envelope, catalog output or fixture hash may change; the
  existing studio core, catalog and MGL exit tests MUST pass unchanged.
- **FR-012**: The core library MUST stay Qt-free and network-free; the new headers MUST not include Qt or network
  headers (guarded by the existing Qt-free core checks).
- **FR-013**: The copied `{code,message}` error structs (about 22) MUST NOT be migrated by this feature; they are left
  to F09.

### Key Entities

- **Error code**: a stable dotted string `<family>.<detail>` naming one kind of failure; part of the public contract
  once registered.
- **Error family**: the first segment (`io`, `json`, `proc`); boundary mappings choose exit codes by family.
- **Exit-code row**: number, meaning key and one-line meaning; the canonical table has rows 0..10.
- **Subset table**: a binary's own list of the exit numbers it uses; must agree with the canonical rows.
- **Boundary mapping**: one function per tool from an error to an exit code (and envelope code).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 11 registered error codes pass the format, uniqueness and family test, and every helper of
  FR-003 matches its hand-written expected value.
- **SC-002**: The agreement check covers all 8 exit tables (core canonical, studio run-time rows, legacy, workspace,
  workspace CLI constants, evidence, parameter parser, MGL) plus the documented repository-checker table, passes on
  the real tables, and fails on each of at least 2 planted mismatches.
- **SC-003**: 0 existing exit codes, error code strings or fixture hashes change: the existing studio core, catalog and
  MGL exit tests pass with no edit to their expectations.
- **SC-004**: Each boundary mapping is tested for all 11 registered codes and at least one unregistered code, with 0
  codes mapped to success.
- **SC-005**: Every string helper of FR-009 passes at least 3 hand-written cases including an empty input; every moved
  caller's existing tests pass unchanged.

## Assumptions

- MG-1006 (census) supplies the caller map; this spec uses the planning note counts until then.
- The canonical meanings are those of the studio table today (0..10); no new exit code is introduced.
- `mg_ledger` keeps its own exceptions (`PythonError`) and exit behaviour; it only gains the ability to include the
  string header later (S2 order).
- Exit code mapping for `proc.*` in `mg_evidence` is internal (1) because a child-process failure inside the tool is
  not a user input problem; MG-1027 may refine this with its own spec.
- Implementation (including the header placement) is decided in the plan; the spec fixes behaviour only.
