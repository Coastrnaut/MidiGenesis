# Research: MG-1006

## R1 Line counting
- Decision: bytes split on LF; a final line without LF counts; CR before LF stripped; a lone CR is content. A small
  state machine per language: C/C++ states code, line comment, block comment, string, char, raw string
  (`R"delim(` ... `)delim"`); CMake `#` outside quotes and bracket comments `#[=*[ ... ]=*]`; hash languages `#`
  outside quotes. A line is non-comment when it has a non-whitespace byte outside comment state.
- Alternatives: cloc/tokei (external tools, rejected: no downloads, not pinned).

## R2 Class table
- Decision: TSV `pattern<TAB>class<TAB>note`; a pattern ending in `/` is a folder prefix, otherwise an exact path;
  longest match wins; rows are review items. Seed rows: src/ include/ tools/ source; tests/ test; specs/ spec; docs/
  docs; root *.md docs; cmake/ .github/ .specify/ .claude/ .autonomy/ plugins/ examples/ CMakeLists.txt
  CMakePresets.json .gitignore .gitattributes LICENSE config; scripts/ script; the five regen_generated outputs
  generated; tests/oracles/fileformat/ test (independent oracle code, not vendor). No vendor folder exists today: the
  class stays available for later rows.

## R3 Regex detection
- Decision: C++: token scan outside comments for `std::regex`/`std::wregex`/`regex` after `using` with a following
  `(`/`{` or a declarator then `(`/`{`; the pattern is the first string literal(s) inside the parentheses (adjacent
  literals joined, raw strings decoded); anything else in the argument (identifier, `+`) makes it `<dynamic>`.
  CMake: `MATCHES "<lit>"`, `string(REGEX MATCH|MATCHALL|REPLACE "<lit>"`, `list(FILTER <l> INCLUDE|EXCLUDE REGEX
  "<lit>"`; unquoted or variable patterns `<dynamic>`.
- Risk rules (ordered): back-reference `\1`..`\9` or a group with an inner unbounded quantifier followed by an outer
  quantifier (`(…+…)+`, `(…*…)*`, `{n,}`) or two unbounded `.*`/`.+` in sequence → high; any unbounded quantifier →
  medium; else low; dynamic → unknown.
- Digest: 12 hex of sha256 of the pattern text (stable across line moves).

## R4 Dependency graph
- Decision: read `compile_commands.json` (`file`, `command` or `arguments`, `output`); include directories from `-I`,
  `/I`, `-isystem`, `-external:I`/`/external:I` (joined or separate forms); resolve `"x"` first in the file's folder
  then include dirs, `<x>` in include dirs; system headers not found are ignored (not edges); a quoted include not
  found is `unresolved-include`. Target from `CMakeFiles/<target>.dir/` in `output`. Transitive closure with a visited
  set; reverse map header → units.
- Test mapping: census rows whose runner is `<host> <target>` (MG-1005) or whose files_named/environment_files name
  the changed path; product targets give `full-gate`.
- Observed rebuild: `ninja -n` after build + touch prints `[i/n] Building CXX object <obj>` lines; the driver collects
  `<obj>` and compares with the graph's affected `output` values (both relative to the fixture build dir). A one
  second `cmake -E sleep` between build and touch avoids equal mtimes (not a timing measurement).
- Missing Ninja or a fixture configure that fails for lack of a compiler: `SKIPPED:` line and CTest
  SKIP_REGULAR_EXPRESSION (skipped, never passed); a build or comparison failure fails the test.

## R5 Trace formats
- Record format: `<reader>\t<absolute path>[\t<status>]`, status `ok` (default) or `attempted`.
- strace: `openat(AT_FDCWD, "<path>", ...) = <n>` or `open("<path>", ...) = <n>`; `= -1` → attempted; optional pid
  prefix `[pid N]` or leading pid number tolerated; other lines ignored.
- `dynamic-only`: the read's checkout-relative path (and its file name) is absent from every reader source file.
- Fixture: `read_trace_fixture <root>` joins "do" + "cs" and a file name list at run time, opens
  `<root>/docs/lab/README.md`-like existing tracked file (driver passes the relative tail split in two arguments so the
  literal never appears in the source), appends the record line when MG_TRACE_READS is set.

## R6 Test honesty
- Decision: the two new drivers are judged by exit code (no PASS_REGULAR_EXPRESSION) so no test-honesty reason is
  needed; mg_add_repo_check registrations keep the existing driver reason.

## R7 Implementation notes (recorded during implement)
- Only files below the source or build root are graph nodes; a header resolved elsewhere (toolchain, Qt) is not
  followed, which keeps the repository run small. On the slot build every unresolved quoted include is an AUTOMOC
  `.moc` file (generated per configuration, not a source edit).
- Build files for FR-009 are `CMakeLists.txt`, `CMakePresets.json` and anything under `cmake/`; a CTest driver script
  elsewhere (for example under tests/) that a census row names is a resource and selects its tests.
- The `full-gate` reason for many product targets names the first and counts the rest, and the `changed` line shows
  at most eight targets, so a core header query stays readable.
- Risk rules are coarse worst-case classes: `\s*[=:]\s*` style adjacent unbounded atoms rank `high` by rule even
  where the classes do not overlap; reviewers record the real purpose and risk under Q-R8-2.
