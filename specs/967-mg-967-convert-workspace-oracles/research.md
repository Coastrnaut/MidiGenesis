# Research: MG-967

## R1 SQLite engine for the schema oracle (D1)
- Decision: QSqlDatabase with the QSQLITE driver, in-memory database, `PRAGMA foreign_keys=ON`, DDL split into
  statements by a test-only splitter (the DDL files have no triggers; the splitter honours quotes and `--` comments and
  is itself checked on a planted script with a quoted semicolon).
- Rationale: the oracle's subject is the DDL and fixtures, executed by the engine the product runs on; expected values
  are hand-written. Python's executescript has no Qt equivalent (QSqlQuery runs one statement).
- Alternatives: vendoring a second SQLite (new third-party code, owner decision); keeping Python (contradicts the
  owner's conversion decision for a file whose subject is not the engine).

## R2 The two adapter oracles (D2)
- Decision: retained in Python until research rules; their docstrings state that independence rests on "a different
  SQLite build than Qt's", which no C++ reader in this tree can provide.
- If accepted: same design as R1 with the read-only `QSQLITE_OPEN_READONLY` connect option; digests computed by the
  test (rows sorted, `_at` columns and durability.verified events excluded) with the test-only sha256.

## R3 Reconcile guard
- Decision: TOOLS is empty since MG-867; the Python audit-hook guard cannot apply to native programs. The C++ test keeps
  NATIVE_TOOLS (5 runs), the tag/HEAD/ledger identity checks around each run, and LINT_BANNED as std::regex (all
  patterns are ECMAScript-compatible: no lookbehind or inline flags). The guard assertions map to "no Python reconcile
  tool exists under scripts/" (a new assertion that fails if one appears).

## R4 ws CLI child processes
- Decision: the lock holder runs through the harness subprocess helper in a background mode with a stop on scope exit;
  the MCP host conversation uses stdin text and reads stdout lines, as the old script did; non-ASCII paths are passed as
  wide strings on Windows.

## R5 cmake -P forms
- Decision: timeline check as cmake -P (regex scan, as other governance scans); baseline tool mutation as cmake -P
  (`file(COPY)`, `string(JSON SET)` to change `songs[3].midi_sha256` and one metric, `execute_process` of the tool,
  exit-code and `DIFF` line checks). Skip when MG_BASELINE_TOOL is unset: print the unittest-style skip line and exit 0
  (same honesty and status).

## R6 Assertion counting rule
- Decision: an assertion site is each call that can record a failure: `check(`, `fail(`, `errs.append(`/
  `errors.append(`, `self.assert*`, bare `assert`, and each pattern of a planted self-test list (one site per list
  entry). The implementing agent counts by reading the file; the regex floors in the spec are minimums.
