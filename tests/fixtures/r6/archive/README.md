# Cross-version archive fixture (MG-676, R6-023)

What this is: a portable archive written once by an older build, used by the cross-version archive test.
How to run it: nothing to run here; the cross-version archive test reads it (run with `ctest --preset
windows-msvc-release`).

`v1-main-01.mgarchive` is a portable archive written once by the MG-676 build (commit in `expected.json`) from the
R6-004 fixture song `../main/songs/main-01.mgl`, through the product CLI:

```text
midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl --into <tmp>/p --json
midigenesis_ws studio export --project <tmp>/p --format archive --out <tmp>/out --json
```

The committed bytes are the reference (an archive is never byte-reproducible: its id and time are new each time), so
the file is never regenerated. `core.r6_archive_cross_version` opens it with every later build: every entry's size and
SHA-256 against the archive manifest, the data-only renders (`renders/index.json`, `renders/<rev>.mid`,
`renders/<rev>.notes.json`) read without the project database and checked against `expected.json` and an independent
MIDI reader, and, in full builds, inspection, import and a re-render of the archived snapshot that must give the same
render bytes. A build that can no longer read this archive fails the test; a deliberate format change bumps the
fixture (a new `v2-...` file beside this one), never an edit of this one.

Size: 641 671 bytes, of which the renders are 152 kB (one head: 10 228 bytes of MIDI and 141 909 bytes of note list).
The renders are readable with any ZIP tool, a MIDI player and a JSON parser.

## `takes-01.mgarchive` (MG-2645)

Three takes and six versions: `main` (a compiled plan, then a hand-made score with an overlap), `ideas` and `every kind` (one of
each kind of event that the loss list counts). It records its origin (Windows x64) and its loss list. Written once by the
MG-2645 build and never regenerated:

```text
mg_qt_tests archive_check_check make <tmp>/takes-01.mgarchive
```

`backlog.r8_372.ac01` checks both archives with `midigenesis_ws check-archive` on every system that runs the suite. On Linux
and macOS that is another system than the one that wrote them; on Windows it is not, and the report says so.
