old: tests/scripts/album_cli_check.py assertions: 46 new: tests/scripts/album_cli_check.cpp
guard: old=if(Python3_EXECUTABLE) inside the Qt block (tests/workspace_cli.cmake, included from tests/qt/CMakeLists.txt) new=the Qt block only (RUN_SERIAL and ENVIRONMENT PATH/QT_PLUGIN_PATH kept)

Counting rule (research R6): one site per `check(` call (41: lines 53, 56, 60, 63, 70, 75, 83, 84, 86, 89, 91, 95, 98,
99, 102, 103, 106, 111, 114, 115, 119, 121, 125, 128, 132, 133, 135, 137, 138, 140, 143, 147, 150, 151, 153, 154, 156,
157, 158, 160, 162; loop sites count once), plus the raising steps of the old check: the `j[...]` lookups of a result
(KeyError / TypeError, counted once at line 60, where the first one sits), the set reply's token (66), the apply
reply's token (92, raised on a refused apply), the manifest `json.loads` (127) and the reads of the exported files
named by the manifest (131). Subject: the real `midigenesis_ws` album verbs over the SQLite store (processes only);
JSON read with the test-only reader, hashes with the test-only sha256; per-call timeout 300 s kept; the fixture folder
tests/fixtures/album is passed as paths (fixture-pins.txt).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 53 | "create: rc=%d %s" | create | ALB-001 | exact |
| 56 | "show on an empty workspace: rc=%d %s" (album null) | create | ALB-002 | exact |
| 60 | "metrics without an album refused: rc=%d %s" (error.code ws.album.none) | create | ALB-003 | exact |
| 60.k | `j["error"]["code"]`, `j["revision"][...]`, `arc[...]`, `t[...]`, `m[...]`, `motifs[...]`, `curves[...]` lookups (KeyError / TypeError raised) | structure | ALB-042 | equivalent |
| 63 | "set: rc=%d %s" (revision number 1; `if FAILS: return 1` after it) | set | ALB-004 | exact |
| 66 | `j["revision"]["token"]` of the set reply (raised when missing) | set | ALB-043 | equivalent |
| 70 | "set without base: rc=%d %s" (exit 7, ws.album.stale) | set | ALB-005 | exact |
| 75 | "add-track %s: rc=%d %s" (branch album-<id>; stops on a non-zero exit) | tracks | ALB-006 | exact |
| 83 | "sequence preview: %s" (order ignition, long-watch, squall-line, first-light) | sequence | ALB-007 | exact |
| 84 | "sequence method" (exhaustive) | sequence | ALB-008 | exact |
| 86 | "preview stored nothing" (token unchanged) | sequence | ALB-009 | exact |
| 89 | "stale apply refused: rc=%d %s" (exit 7, ws.album.stale) | sequence | ALB-010 | exact |
| 91 | "apply: rc=%d %s" (revision number 6) | sequence | ALB-011 | exact |
| 92 | `j["revision"]["token"]` of the apply reply (raised when missing or the reply is not JSON) | sequence | ALB-044 | equivalent |
| 95 | "check passes: %s" (arc.pass true) | arc | ALB-012 | exact |
| 98 | "template and margin reported" (classic-v1, abs(margin - 0.05) < 1e-9) | arc | ALB-013 | exact |
| 99 | "check order" | arc | ALB-014 | exact |
| 102 | "readings of %s" (source measured and plan_energy, notes_per_second, mean_velocity, energy present) | arc | ALB-015 | exact |
| 103 | "8 rules" | arc | ALB-016 | exact |
| 106 | "history: %s" (6 revisions, last token current) | history | ALB-017 | exact |
| 111 | "stable after reopen" (album and revision hash equal in two shows) | roundtrip | ALB-018 | equivalent |
| 114 | "hash = SHA-256 of canonical album bytes" | roundtrip | ALB-019 | equivalent |
| 115 | "slots by position" (opener, down, up, closer) | roundtrip | ALB-020 | exact |
| 119 | "export inside workspace refused: %s" (exit 7, ws.cli.inside_workspace) | export | ALB-021 | exact |
| 121 | "export: rc=%d %s" (files 9) | export | ALB-022 | exact |
| 125 | "export folder content: %s" | export | ALB-023 | exact |
| 127 | `json.loads(manifest.json)` (raised on non-JSON) | export | ALB-045 | equivalent |
| 128 | "manifest header" (schema mg.album.export/1, revision = token, 4 tracks) | export | ALB-024 | exact |
| 131 | `(out / t[kind]).read_bytes()` (raised when a listed file is missing) | export | ALB-046 | equivalent |
| 132 | "hash of " + file | export | ALB-025 | exact |
| 133 | "SMF header " + file | export | ALB-026 | exact |
| 135 | "existing folder refused: %s" (exit 7, ws.cli.exists) | export | ALB-027 | exact |
| 137 | "overwrite allowed: %s" | export | ALB-028 | exact |
| 138 | "overwrite leaves exactly the album files" | export | ALB-029 | exact |
| 140 | "no temporary folders left: %s" | export | ALB-030 | exact |
| 143 | "text check output" (classic-v1 and pass) | metrics | ALB-031 | exact |
| 147 | "metrics: rc=%d %s" (ok true) | metrics | ALB-032 | exact |
| 150 | "metrics schema" | metrics | ALB-033 | exact |
| 151 | "metrics order" | metrics | ALB-034 | exact |
| 153 | "BEACON recurs in 3 tracks" | metrics | ALB-035 | exact |
| 154 | "TIDE recurs in 4 tracks" | metrics | ALB-036 | exact |
| 156 | "tempo curve" (rounded values 116, 92, 124, 84) | metrics | ALB-037 | exact |
| 157 | "tempo directions" (dud) | metrics | ALB-038 | exact |
| 158 | "metrics stored nothing" | metrics | ALB-039 | exact |
| 160 | "album unchanged after metrics" | metrics | ALB-040 | exact |
| 162 | "text metrics output" (BEACON, recurring, tempo) | metrics | ALB-041 | exact |

Equivalent rows:
- ALB-042..046: an uncaught KeyError / TypeError / JSON error of the old check (traceback, exit 1, no OK line) becomes
  one `FAIL <id>: missing field <what>` line and exit 1 at the same step; Python's `and` short-circuit order is kept,
  so a lookup runs only where the old one ran.
- ALB-018: equality of the two `album` objects with the test-only reader (value equality; both from the same program).
- ALB-019: the old check hashed `json.dumps(album, sort_keys=True, separators=(",", ":"), ensure_ascii=False)` in
  UTF-8. The new program writes the same text itself (sorted keys by code point, which is UTF-8 byte order; the same
  string escapes; Python number spelling: integers as digits, floats in shortest repr with `.0` for integral values and
  exponent form outside 1e-4..1e16) and hashes it with the test-only sha256. The workspace path keeps its non-ASCII
  name (`Lantern älbum`), passed to the program as UTF-8.
