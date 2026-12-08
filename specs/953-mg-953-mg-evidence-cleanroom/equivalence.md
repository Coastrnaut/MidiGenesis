# Equivalence report: `mg_evidence cleanroom` against evidence.py cleanroom (MG-953)

Old code: `scripts/experiments/evidence.py` rel_to, checkout_state, step, cleanroom_presets, cleanroom_build, cleanroom,
cleanroom_md and cleanroom_main (with compare_bundles of MG-795). New code: `tools/evidence/cleanroom.cpp` over MG-910's
`compareReport` and `cleanroomMd` (tools/evidence/bundle.cpp) and the timed child start `runTimed`
(tools/evidence/proc.cpp, through `mg_evidence_poll exec`).

## Inputs and classes

Only S and P inputs (no registered input, never out/r6-holdout, its backup or the sealed briefs):

- S: the MG-791 synthetic fixture run folder (tests/r6/pipeline/bundle/fixture-run), bundled in a temporary folder.
- P: planted bundle pairs (one content byte, a removed and an added file, volatile fields only, an edited bundle, a
  bundle without manifest), a planted git root (MG-786 entry E81 with the repository's scripts/experiments copied in),
  planted commits on it (a broken registry, a CMakePresets.json without a matching preset) and a planted reference
  with one changed content byte.

Registered mode is exercised only for its failure record (no matching preset: configure exit 5, nothing built).

## Comparisons

- governance.r6_cleanroom_compare and governance.r6_cleanroom_planted_diff run their unchanged cases once per tool
  (`--evidence`); the compare test also requires both tools' report files to be byte-identical.
- evidence.r7_cleanroom (tests/r6/r7/cleanroom_check.py): every case runs both tools with the same arguments into
  separate report folders; exit codes, the error line and cleanroom-report.json plus cleanroom-report.md are compared
  byte for byte after blanking the run-id timestamp in `worktree` (declared volatile) and, in commit mode, the
  environment differences (declared below). Cases: identical, one content
  byte, volatile only, edited bundle, four usage and input failures, the development clean room (identical, worktree
  removed, main checkout unchanged), a missing commit (worktree_add 2), a changed reference (content_differs), a missing
  reference (exit 3), no matching preset (configure 5) and a broken registry (run_all fails). One planted changed
  report byte must be reported.

## Condition 10: old silent defaults

| Old default | New class |
|---|---|
| `read_json(EVIDENCE_BUILD) or {}` (no record before MG-769) | optional, same default |
| `(record.get("configurations") or {}).get("release") or {}` | optional, same default |
| `rel.get("clis") or DEFAULT_CLIS` | optional, same default |
| `rel.get("preset") or "windows-msvc"`, `rel.get("named_as") or "windows-msvc-release"` | optional, same default |
| `read_json(src / "CMakePresets.json") or {}` and the preset `.get`s | optional; no match keeps configure exit 5 |
| `git(...) or ""` (rev-parse, branch, worktree list, status) | optional (git's own output; an empty sha is worktree_add 2) |
| the bundle manifest's `content_root` | MG-910's census (required there) |

## Condition 5: raise map

| Old | New |
|---|---|
| Fail(EXIT_USAGE) option rules | exit 2, same text (argparse's own errors keep exit 2 with the mg_evidence usage text, declared) |
| Fail(EXIT_IO) bundle or reference missing | exit 3, same text |
| MG-910 verify's Fail(EXIT_VALIDATION) (no manifest) | exit 5 |
| OSError or TimeoutExpired in a step | that step's exit code -1 |
| any other exception inside the try block | the cleanup still runs (worktree removed); then exit 3 `cleanroom internal: <what>` (Python: traceback) |

## Research R2 (T006)

The registered build runs `cmd /c "start /belownormal /wait /b <command> & call exit %^errorlevel%"`. A planted
failing command through the same wrapper (`cmake -P <missing file>`) returns a non-zero exit (checked by hand on the
slot, exit 1), so a failed build is a non-zero build step.

## Declared differences (5.3)

- The pipeline driver is `mg_evidence run-all`: the clean room's own built mg_evidence (copied with mg_evidence_poll
  to `<run>/driver/`) in registered mode, the calling mg_evidence in development mode; `mg_evidence` is added to the
  build targets. `<run>/bin` holds exactly what evidence.py copies.
- `--root` defaults to the current folder (evidence.py: its own repository).
- The run-id timestamp in `worktree` and the default report folder name are volatile.
- In commit mode the candidate bundle is written by the driver's own run-all, so `environment_differences` (volatile
  fields only, for example `host` against `[8].envelope_sha256`) reflect the driver; evidence.r7_cleanroom blanks that
  list in the JSON and Markdown reports of commit-mode cases and compares everything else byte for byte.
- `branches` comes from `git show-ref --heads` (the same refnames as `git branch --list --format=%(refname)`, which
  the process helper refuses on Windows because of the `%`).
- The registered build on Linux uses `nice -n 10 cmake --build ...` instead of the Windows wrapper.
