old: tests/scripts/r6_version_json_check.py assertions: 30 new: tests/scripts/r6_version_json_check.cpp
guard: old=if(Python3_EXECUTABLE) new=none (tests/playback/CMakeLists.txt; TIMEOUT 300, the Qt-tree ENVIRONMENT PATH/QT_PLUGIN_PATH and MG_GIT (when find_package(Git) found git) kept; the MIDIGENESIS_BUILD_QT choice of 4 or 6 arguments kept)

Counting rule (research R6): one site per `check(` call (29: version_json 15 at lines 42, 44, 48, 50, 51, 53, 54, 55,
56, 57, 64, 65, 68, 70, 71; capture 6 at 81, 94, 96, 103, 106, 109; manifest 6 at 117, 119, 122, 125, 127, 133; main 2
at 147, 149; loop sites count once), plus the raising `json.loads` of the bundle's generation_settings.json (line 124).
FAIL lines keep the old `FAIL: <message>` spelling. Subject: `--version --json` of the real midigenesis (and
midigenesis_ws, midigenesis_ws_mcp in Qt trees) and cmake/MidiGenesisBuildProvenance.cmake in script mode, all run as
processes; git only on a local temporary repository; per-call timeout 120 s kept.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 42 | "{name} --version --json exit {rc}: {stderr}" | version | VJ-001 | exact |
| 44 | "{name} --version --json prints one line (got {n})" | version | VJ-002 | exact |
| 48 | "{name} --version --json is not JSON: {e}" (then returns {}) | version | VJ-003 | exact |
| 50 | "{name} keys {sorted(obj)} != {sorted(KEYS)}" | version | VJ-004 | exact |
| 51 | "{name} qt is a boolean" | version | VJ-005 | exact |
| 53 | "{name} {k} is a 1..64 byte string" (each key but qt) | version | VJ-006 | equivalent |
| 54 | "{name} sourceCommit format: {v}" (`^([0-9a-f]{40}(-dirty)?<BAR>unknown)$`) | version | VJ-007 | exact |
| 55 | "{name} fpMode {v}" (precise, fast, strict, unknown) | version | VJ-008 | exact |
| 56 | "{name} buildType {v}" (Debug, Release, RelWithDebInfo, MinSizeRel, unknown) | version | VJ-009 | exact |
| 57 | "{name} engineVersion {v}" (starts with "midigenesis ") | version | VJ-010 | exact |
| 64 | "{name} {k} holds a path separator" | privacy | VJ-011 | exact |
| 65 | "{name} {k} holds the user name" | privacy | VJ-012 | equivalent |
| 68 | "{name} plain --version unchanged" | plain | VJ-013 | exact |
| 70 | "{name} --version --yaml exit {rc} (want 2)" | plain | VJ-014 | exact |
| 71 | "{name} --version --yaml prints no JSON" | plain | VJ-015 | exact |
| 81 | "capture script failed: {rc} {stderr}" | capture | VJ-016 | exact |
| 94 | "outside git -> unknown" | capture | VJ-017 | exact |
| 96 | "git not found: clean and -dirty capture cannot be checked" | capture | VJ-018 | exact |
| 103 | "git commit in temp repo: {stderr}" | capture | VJ-019 | exact |
| 106 | "clean capture {clean} != {head}" (and a 40-character head) | capture | VJ-020 | exact |
| 109 | "dirty capture {dirty} != {head}-dirty" | capture | VJ-021 | exact |
| 117 | "generate exit {rc}: {stderr}" | manifest | VJ-022 | exact |
| 119 | "export exit {rc}: {stderr}" | manifest | VJ-023 | exact |
| 122 | "no {settings}" (then returns) | manifest | VJ-024 | exact |
| 124 | `json.loads(generation_settings.json)` (raised on non-JSON) | manifest | VJ-030 | equivalent |
| 125 | "manifest build {build} != {expected}" | manifest | VJ-025 | equivalent |
| 127 | "reproduce with build: {rc} {stdout}" | manifest | VJ-026 | exact |
| 133 | "reproduce without build: {rc} {stdout}" | manifest | VJ-027 | equivalent |
| 147 | "{stem} differs from midigenesis: {obj} vs {base}" | trees | VJ-028 | equivalent |
| 149 | "Qt programs built: qt must be true" | trees | VJ-029 | exact |

Equivalent rows:
- VJ-006: the old loop ran over a Python set (arbitrary order); the new program checks the same five keys in sorted
  order. Same set of FAIL lines, possibly in another order.
- VJ-012: the user name comes from LOGNAME, USER, LNAME, USERNAME (first set), as Python's getpass.getuser reads them;
  getpass's password-database fallback does not exist on Windows (the old check then compared nothing, as the new one
  does when none is set). Lower-casing is ASCII.
- VJ-025 / VJ-028: dict equality of the old check becomes the test-only reader's value equality (strings and a bool
  only, so spelling does not matter); diagnostics print sorted-key JSON instead of Python dict reprs.
- VJ-027: the old check re-wrote the settings with `json.dumps` after popping `build`; the new program removes the
  top-level `build` member from the written text and keeps every other byte. The product reads the same values.
- VJ-030: the old check raised on a non-JSON settings file; the new program prints a FAIL line and stops that step.
`shutil.which("git")` is the search path with PATHEXT suffixes on Windows (MG_GIT first, as before); the temporary
folders are `<WORK_DIR>/r6vj-<unique>` and `<WORK_DIR>/r6vj-bundle-<unique>` as tempfile.mkdtemp made them; the
isolation variables (GIT_CONFIG_NOSYSTEM, author/committer, GIT_CEILING_DIRECTORIES) are unchanged; `a.txt` is written
as a text file (CRLF on Windows, as Python's write_text did).
