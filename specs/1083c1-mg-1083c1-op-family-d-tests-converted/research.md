# Research: MG-1083c1

- R1 Program. Decision: new program r7_op_harness (mg_core_tests runner). Rationale: own argument contract and oracle;
  no product link. Alternative: cases in r6_runner_harness (rejected: that program's contract is --repo/--python/--git
  and its tests are governance runner tests).
- R2 Oracle launch. Decision: read studio.py of `$MG_R7_ORACLE_RUNNER/scripts/experiments`, require each of the two
  lines (`sys.path.insert(0, str(Path(__file__).resolve().parent))`, `REPO = Path(__file__).resolve().parents[2]`)
  exactly once, replace them with the export lib path and the repository path written as Python string literals
  (repr form: single quotes, backslashes doubled), write `<work>/oracle-studio.py`, run it with `python -I`. The
  repository path is the source tree (`--repo`, new argument, CMake passes PROJECT_SOURCE_DIR; old: the file's
  parents[3]). Python interpreter: `--python` (new argument; old: sys.executable).
- R3 Environment of both tools. Decision: as before, `MG_EVIDENCE_PYTHON=<python>` added to the inherited environment.
- R4 Output comparison. Decision: CRLF -> LF on stdout and stderr; stderr compared unless the oracle's exit is 1.
- R5 JSON. Decision: transcript rewrites use mgh::canonical when it matches Python's json.dumps(sort_keys=True,
  separators=(",", ":")) with ensure_ascii; verified on the recorded transcripts by re-linking the unedited chain and
  comparing bytes (a case-internal self-check).
- R6 Absolute-path scan. Decision: std::regex (ECMAScript, multiline emulated per line) of the old pattern; the
  negative look-behind is emulated by checking the previous character.
- R7 Mutants. Decision: copies of the export (scripts/experiments only plus what studio.py needs) with one literal
  replaced in studio.py; MG_R7_ORACLE_RUNNER pointed at the copy for both old and new. Each mutant names the cases
  expected to fail.
- R8 Census routes. op_check.py row dropped from census and family D; no other file loses its last importer
  (op_check.py imports no local module; it runs plant.py as a subprocess, which other tests still use).
