# Research: MG-1005 test census

## R1 Listing source
- Decision: CTest `--show-only=json-v1` only (kind `ctestInfo`, version 1.0: `backtraceGraph{commands,files,nodes}`,
  `tests[]{name,config,command?,backtrace,properties[]}`).
- Rationale: brief and PM condition (census rows from the json-v1 listing only); runs no test.
- Facts (planning listing, slot-2 Debug, 2,008 tests): 1,326 entries have no `command` in an unbuilt tree;
  properties seen: DEPENDS, ENVIRONMENT, ENVIRONMENT_MODIFICATION, FAIL_REGULAR_EXPRESSION, FIXTURES_REQUIRED,
  FIXTURES_SETUP, LABELS, MG_SKIP_REASON, PASS_REGULAR_EXPRESSION, PROCESSORS, RESOURCE_LOCK, RUN_SERIAL,
  SKIP_REGULAR_EXPRESSION, SKIP_RETURN_CODE, TIMEOUT, WILL_FAIL, WORKING_DIRECTORY (DISABLED and FIXTURES_CLEANUP
  appear only when set). List values are arrays, scalars are string/number/bool.
- Alternatives: parsing CTestTestfile.cmake (rejected: CMake-language parsing, duplicates CTest), running tests
  (forbidden).

## R2 Registration chain
- Decision: walk `nodes[backtrace]` through `parent`; each node with `line` contributes `<file>:<line>`
  (innermost first, joined by ` < `). Out-of-range index: `unresolved-backtrace`, row uncertain.

## R3 Runner key and families
- Decision: reuse test-honesty's program key rule (script after `-P` for cmake, first non-option argument for
  python, else executable base name), lower-case, `.exe` dropped; for `mg_core_tests`/`mg_qt_tests`/
  `mg_studio_tests` the key adds the first argument (`mg_core_tests <program>`) because those runners host many
  programs. Unresolved command: runner `unresolved`. Family = rows of one configuration with the same key.

## R4 Timing files
- Decision: `--timing <config>=<file>`; `CTestCostData.txt` (lines `<name> <runs> <avg>` up to `---`) gives kind
  `running-average`; `LastTest.log` (`N/M Test: <name>` then `Test time = <s> sec`) gives `single-run`. Unknown format:
  exit 2. A test absent from the file: `unknown`; no file for the configuration: `not-given`.
- Rationale: both formats exist on this host today (planning note §2); no new samples (paid window).

## R5 Fingerprint
- Decision: sha256 (first 16 hex) of the fact columns joined by tab (Clarifications Q1), computed after path
  placeholders so a checkout move does not change it.

## R6 Bounded inventory
- Decision: a root that is itself a link or junction is `not-followed`; exclusion names compared ASCII
  case-insensitively; iterative walk with `std::filesystem::directory_iterator` per directory; `symlink_status` checked before
  descent (`is_symlink`), and on Windows also `is_other`/reparse detection through `symlink_status` type (junctions
  report as `junction`/`not_found` on MSVC STL; anything not a plain directory or regular file is `not-followed`);
  excluded names tested before opening the directory; `directory_iterator` error_code failure records `inaccessible`.
  Roots: relative, no `..` component, resolved under the checkout with `weakly_canonical` and checked as a prefix.
- Alternatives: `recursive_directory_iterator` with `skip_permission_denied` (rejected: descends before the name
  check can prune and hides inaccessible entries).

## R7 Shared reader location
- Decision: `helpers/ctest_json.cpp` with declarations in `repo_check.h` (the helpers' common header), as the other
  helpers. windows-only-labels keeps its own property interpretation; only the listing read, `argValue` and program
  key move.

## R8 Output paths
- Decision: `--source-root` defaults to the checkout root, `--build-root` optional; longest prefix replaced by
  `<src>`/`<build>`, case-insensitive on Windows-style drive paths; backslashes normalised to `/`.
