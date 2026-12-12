# F08 planning note: small shared utilities and explicit errors

Static planning only (no MG ids yet, no Spec Kit, no build). Branch `round8/plan-f07-f08`, cut from round8/integ
e2e2415c6. Line numbers are at that commit. Counts are grep counts and approximate; F05's census replaces them.

## 1. Scope

Plan handle R8F08 (master plan §6), phase 2A, entry F05 and the F07 seam. Owner/reviewer: core and independent
oracle reviewer. Decision rows 12B, B02-B06, DM-030, L05.

Acceptance references (§6.2):
- **R8F08-AC01** JSON precision: int boundary, fractional value, duplicate key, malformed UTF-8: exact types, clear
  error; no silent truncation or partial object.
- **R8F08-AC02** atomic write: disk-full/permission failure during replacement leaves the old file intact (or a
  documented atomic recovery); no partial accepted state.
- **R8F08-AC03** hash: published SHA-256 vectors and a large streamed file; a read failure is not an empty-file digest.
- **R8F08-AC04** process result: nonzero exit, timeout, malformed output, huge stderr: typed status separates exit,
  timeout, parse and resource cap; no swallowed error, no unbounded allocation.
- **R8F08-AC05** deterministic ordering: unordered map serialized repeatedly gives one canonical order and version;
  semantically ordered events are never reordered.
- **R8F08-AC06** oracle contamination (shared with R8F33-AC01): contamination rejected; generic harmless support only
  where rule R1 allows.

Exit: published hash goldens, JSON precision, atomic failure/recovery, timeout/oversize tests, planted oracle
contamination. Remove duplicates only after a caller map. Not in F08: file moves and target splits (F09), regex and
redaction (F10), resources (F07), the independent oracles themselves (F33/F34).

## 2. Current code facts

### 2.1 Canonical implementations that already exist

| Area | Canonical | file:line | Use |
|---|---|---|---|
| errors | `mg::Error{code,message}`, `Result<T>`, `Status` | include/midigenesis/core/result.h | ~830 files |
| text I/O | `readText(path, maxBytes=256 MiB)`, `writeTextAtomic(path, text, keepBackup)` | src/core/project.cpp:141, :105 | ~42 / ~20 files |
| byte I/O | `readFileBytes`, `writeFileAtomic` (same algorithm, no backup) | src/midi/smf.cpp:737, :751 | |
| paths | `mg::pathFromUtf8`, `pathToUtf8` (native separators) | include/midigenesis/core/fs.h:7, :10 | ~279 files |
| SHA-256 | `sha256Hex(string)`, `sha256Hex(bytes)`, `sha256File` (1 MiB streaming) | src/core/project.cpp:17-80 | ~290 files |
| JSON | `mg::Json` (sorted map, int64/double split, size/depth limits, duplicate key refused `json.duplicate_key`) | src/core/json.cpp:183, :345 | ~446 files |
| process | `platform::runCommand` (CommandResult{exitCode,out,err}), `runShellPipe` | include/midigenesis/core/platform.h:109-115; platform.cpp:58 | ~10 files |
| UTF-8 check | `isValidUtf8` | include/midigenesis/mgl/ast.h:62 | 18 files |
| FNV-1a | `fnv1a64` | src/core/random.cpp:11 | |
| exit codes | `enum ExitCode` 0-10 | src/cli/studio_core.h:36 | |

### 2.2 Gaps against the ACs (canonical code)

- AC01: `Json(std::uint64_t)` casts to int64 without a check (include/midigenesis/core/json.h:30): values above
  INT64_MAX wrap silently. `asInt` truncates a fractional double (src/core/json.cpp:37-43). The parser checks
  control characters (json.cpp:278) and surrogates (:291-302) but I found no UTF-8 validation of raw bytes in strings
  (to confirm in the spec with a fixture).
- AC02: `writeTextAtomic` writes `<target>.tmp`, flushes, renames (project.cpp:105-135); no FlushFileBuffers/fsync.
  The only durable flush is src/workspace_qt/project_lock.cpp:166 (FlushFileBuffers) and :207 (fsync). A fixed
  `.tmp` name also collides when two writers target one file.
- AC03: canonical `sha256File` returns a Result, so a read failure is an error; some wrappers do not check the
  file kind (tools/evidence/files.cpp:82 vs results.cpp:52, which does).
- AC04: `runCommand` has no timeout and no output cap (platform.h:109-115). Bounded runners exist only outside
  the product: tests/harness/subprocess.h `mgh::run` (timeout, startFailed, job object; independent by rule),
  tools/repo_check/checks/offline_probe_os_windows.cpp:325 (used by mg_evidence_poll because runCommand has no
  timeout), src/qt/worker.cpp (QProcess limits), src/qt/sandbox.cpp:65.
- AC05: `mg::Json::dump` is sorted and canonical. Nine Python-float-repr copies exist (§2.3), each a chance of a
  different spelling.

### 2.3 Duplicates (definitions, not calls)

File I/O:
- Atomic writers outside core: tools/evidence/files.cpp:54 `atomicWrite` (20 files), tools/ledger/ledger.cpp:156,
  tools/ledger/validate.cpp:172 (ignores failures), tools/repo_check/checks/lab_bin.cpp:365, src/ai/key_ring.cpp:334,
  src/orchestration/candidate_export.cpp:45 (hard link, no overwrite), src/cli_ws/ws_cli.cpp:1355 (folder swap),
  tests/tools/ux_inventory.cpp:266 and screenshot_inventory.cpp:165 (Qt). Qt code uses QSaveFile (fine; stays).
- Read/write copies: tools/evidence/files.cpp:28/36 (63 files), tools/repo_check/helpers/files.cpp:18/26 (~80
  files), tools/repo_check/helpers/py_json.h:872/892, pystyle.h:103, release_util.h:35, r6_283_util.h:237,
  r6_284_util.h:26, r6_277_jobs.h:43, tools/ledger/text.cpp:11/19, reports.cpp:448, bind.cpp:42, round.cpp:149;
  src/platform/platform.cpp:29 (returns "" on error), src/analysis/corpus.cpp:42, src/workspace/backup.cpp:112,
  src/cli/judge_cli.cpp:37, src/cli/studio_stats_shared.h:66, src/analysis/experiment_stats_validate.cpp:104,
  src/cli/studio_lab.cpp:77, src/cli/studio_theory_fixtures.cpp:46, src/cli/studio_music_inputs.cpp:43.
  About 159 local copies in tests (left to F24; converted tests use mgh:: by rule).

Paths:
- UTF-8 path copies: tools/repo_check/helpers/paths.cpp:9/13 and tools/evidence/files.cpp:12/16 use the generic `/`
  form; src/platform/platform.cpp:24 `utf8Path` generic; tools/ledger/ledger.cpp:15/19 native. The generic form is a
  deliberate output format in evidence and repo_check.
- Containment checks (7 variants, different case and canonicalization rules): src/cli/studio_core.cpp:298 and
  src/cli/studio_album_export.cpp:86 (identical), src/cli_ws/ws_cli.cpp:390 (always case-insensitive),
  src/cli/studio_theory_fixtures.cpp:61, src/workspace/disk_fault.cpp:72, src/mcp/workspace.cpp:24 (no
  canonicalization), src/analysis/corpus.cpp:647 (strict proper ancestor; keep).
- Repo-root discovery (3 rules): tools/repo_check/helpers/paths.cpp:25 (CMakePresets.json), tools/ledger/ledger.cpp:92
  (.git), tools/evidence/op_session.cpp:120 (scripts/experiments/studio.py).

Hashing:
- Extra SHA-256 cores: tools/repo_check/checks/shot_util.cpp:31 and tools/repo_check/checks/ux_inventory.cpp:63
  (redundant: repo_check links mg_core); tools/ledger/sha256.cpp:62 (needed: mg_ledger has no mg_core,
  tools/ledger/CMakeLists.txt:7, :38).
- Wrong-way link: mg_repo_check compiles the independent oracle tests/oracles/fileformat/sha256.cpp
  (tools/repo_check/CMakeLists.txt:46) and uses it in release_util.h:298, r6_283_util.h:245, holdout_seal.h:42.
- CRC-32 three times: src/workspace/archive_container.cpp:75, tools/evidence/zipstore.cpp:33,
  tools/repo_check/checks/shot_util.cpp:75.
- FNV-1a: copies in src/pianoroll/proposal.cpp:16, render_cache.cpp:21, src/orchestration/pairwise_judge.cpp:39,
  src/analysis/analysis.cpp:596, src/mcp/studio/studio_toolsafety_fuzz.cpp:55. All of these and `fnv1a64` use
  offset basis `1469598103934665603` (not the standard 14695981039346656037, which src/mgl/motif.cpp:38 uses).
  Both are pinned in outputs: merging must keep each caller's basis (named constants), never "fix" it.
- LF-normalized hash/text: corpus.cpp:98-99 `sha256LfOf`, tools/evidence/files.cpp:73/88, `pyjson::lf`
  (include/midigenesis/analysis/py_json.h:32), comparative_benchmark.h:54, about 14 test `lf()` copies.

JSON:
- Product: mg::Json (canonical); `pyjson` Python-style dumps on it (include/midigenesis/analysis/py_json.h);
  mgevidence canonjson (tools/evidence/canonjson.h:39) on mg::Json.
- Separate parsers: tools/repo_check `py::Value` (helpers/py_json.h:261, ~52 files), `ux::PJ`
  (checks/ux_json.h:20, duplicates py::Value), tools/ledger `mgledger::Value` (json.h:18; big ints as text; needed
  without mg_core), tools/evidence `OValue` (run.h:122; ordered, repr only).
- Independent by rule: tests/harness/json_canon.h:26 `mgh::JsonValue`, tests/oracles/metric_family/json.h:14,
  src/mcp/studio/studio_toolsafety_oracle.cpp:262.
- Python float repr nine times: py_json.h:154, ux_json.cpp:174, r6_280_py.h:175, pystyle.h:176, ledger json.cpp:417,
  evidence run_render.cpp:33, canonjson `pyFloatRepr`, `pyjson::repr`, tests/oracles/stats/pyfmt.cpp:14 (oracle).
- UTF-8 validators beside `isValidUtf8`: src/workspace/service.cpp:226, archive_import.cpp:46,
  src/cli/studio_music_inputs.cpp:239, src/ai/structured.cpp:275, tools/evidence/pyfmt.cpp:273, three in repo_check.

Process:
- About 16 test files run children through ad-hoc `_popen` with `2>NUL` (for example tests/cli/studio/catalog:139,
  critique:350, provider:62, tests/r6/audit:163, tests/tools/profile_tool.cpp:418). Test-side; F24 or F08 test group.

Errors and exit codes:
- About 22 `{code,message}` structs that copy `mg::Error` (orchestration `*_specialist.h` OrcError, HarmonyError,
  BassError, ... ; workspace/{schema,health}.h; midi/smf.h; composer/quickstart.h; src/mcp/music_context.h;
  tools/evidence/refusals.h).
- Exceptions: tools/evidence EvidenceError (cli.h:33), OpError (op.h:41), AnalysisError, CanonError; tools/ledger
  PythonError, ParseError, PremergeUsageError; repo_check py::Error plus per-check InputError/UsageError/Fail copies
  in about 16 checks; src CorpusError (analysis/corpus_util.h:17), V2Error (theory/fixtures_v1.cpp:2569).
- Exit-code tables: src/cli/studio_core.h:36 (canonical), subsets in src/cli_ws/ws_cli.h:15-21,
  tools/evidence/cli.h:22-27, src/cli/param_parse.h:19-21, include/midigenesis/mgl/exit_codes.h:12; repo_check
  uses different meanings (tools/repo_check/repo_check.h:26-28: 1 = defects, 2 = error).

Strings (no shared header): lower/asciiLower ~68 definitions, trim 17, strip 25, join 36, replaceAll 30, endsWith
17, startsWith 8, splitLines 19 (repo_check paths.cpp:46 follows Python `splitlines`; others do not), CSV
helpers identical in src/analysis/human_study.cpp:21/28 and blind_listening.cpp:33/40.

## 3. Proposed design

Principle: reuse the existing core implementation, add the missing checks, then move callers. One explicit error
style. No new framework.

### 3.1 Layering

- `mg_platform` (no Qt, no mg_core) gets the helpers that mg_ledger also needs: `core/text.h` (asciiLower, trim,
  split, join, replaceAll, startsWith/endsWith via std, crlfToLf), byte file I/O and atomic write, SHA-256, and the
  bounded process runner. mg_core keeps its public names as thin forwards, so no caller changes in step 1.
  Alternative if the PM prefers: a new `mg_util` static library below both (open question 1).
- Python-exact helpers (`py::`, `pyjson::`, canonjson) stay separate because they reproduce Python bytes. They get one
  shared float repr (`pyjson::repr`) where mg_core links.
- Independent code stays unlinked: tests/oracles/**, tests/harness/**, r6t helpers, studio_toolsafety_oracle.cpp,
  theory fixtures (only core json/random/sha256, governance.r7_generator_independence). F08 does not consolidate them.

### 3.2 Explicit-error convention

- Product and tools return `mg::Result<T>` / `mg::Status` with a dotted, stable code (`io.not_found`, `io.too_large`,
  `io.rename`, `json.duplicate_key`, `json.int_range`, `proc.timeout`, `proc.output_cap`, `proc.start`). Message names
  the path or field; no secrets.
- Exceptions only at a command boundary that already uses them (mg_evidence `EvidenceError` maps code to exit code);
  new helpers never throw. No `bool` success flags and no "" for failure in new helpers.
- New code uses `mg::Error`; the ~22 copied `{code,message}` structs migrate only when their file is touched for F08
  or F09 (they are type-distinct in public headers; changing them is an API change, F09 decides).
- One exit-code table: `studio_core.h` ExitCode stays canonical; ws_cli/evidence/param_parse/mgl tables become
  references to it. repo_check keeps its own meaning (1 = defects) but names it in one header (open question 4).

### 3.3 Concrete helper changes

- JSON (AC01, AC05): `Json(uint64_t)` refuses or stores out-of-range values explicitly (factory `Json::fromUint`
  returning Result, ctor kept for in-range use with an assert); `asIntExact` returning Result (fractional or
  out-of-range = error) beside the old lenient `asInt`; raw-byte UTF-8 check in the parser using the one
  `isValidUtf8` (moved from mgl/ast.h into core). Serialization order is already canonical; add a version field only
  where a schema needs it. Arrays keep their order.
- Atomic write (AC02): one implementation: unique temp in the same folder, write, flush, FlushFileBuffers/fsync,
  `MoveFileExW(REPLACE_EXISTING|WRITE_THROUGH)` on Windows, `rename` + folder fsync on POSIX; old file untouched on any
  failure; temp removed. Byte and text overloads; optional backup kept. A test-only fault hook (existing pattern:
  tools/evidence/files.cpp kill-point hook, src/workspace/disk_fault.cpp) injects ENOSPC/EACCES at each step.
- Hash (AC03): keep the core SHA-256; add `sha256HexLf`; mg_ledger keeps its copy until it can link mg_platform's
  helper, then switches; repo_check drops shot_util/ux_inventory cores and stops compiling the oracle file.
- Process (AC04): `platform::runBounded(program, args, {timeout, maxOut, maxErr, cwd, stdin})` returns
  `{kind: exited|timeout|start_failed|output_cap, exitCode, out, err, truncated}`; Windows job object (kill tree),
  POSIX process group. Design follows mgh::run and tree_runner but is a separate product implementation (mgh stays
  independent). mg_evidence_poll's reuse of offline_probe moves to it.
- Paths: `pathToGenericUtf8` added beside the native one; one `isInsideDir(target, dir, CaseRule)`; one
  `findRepoRoot(start, marker)` used by tools only (product never needs a repo root, see F07).
- FNV-1a: `fnv1a64(s, basis = kMgFnvBasis)` with two named constants (`kMgFnvBasis = 1469598103934665603`,
  `kStdFnvBasis`), each caller keeps the basis it has today (outputs pinned).

### 3.4 Order of work

Caller map first (from F05 census), then: add the checks to canonical helpers with tests; move product callers in
src; move tools; delete copies only when the caller map shows zero users. Each step is behavior-neutral except the
separately approved AC01 refusals (out-of-range int, invalid UTF-8), which are defect fixes and need owner/PM approval
as intentional changes.

## 4. File ownership (F08)

Will touch: `include/midigenesis/core/{result.h,json.h,fs.h,platform.h,text.h(new),hash.h(new)}`,
`src/core/{json.cpp,project.cpp,random.cpp}`, `src/platform/**` (atomic write, bounded runner, text),
`src/midi/smf.cpp` (I/O forwards only), the duplicate definitions listed in §2.3 inside src/ (call-site edits only),
`tools/evidence/files.cpp`, `tools/evidence/results.cpp`, `tools/evidence/poll/**`, `tools/repo_check/helpers/{files,paths}.cpp`,
`tools/repo_check/checks/{shot_util,ux_inventory}.cpp`, `tools/repo_check/CMakeLists.txt:46` (oracle source line),
`tools/ledger/{sha256,text}.cpp` (only after the lead's four-digit id chore has merged), and new tests under
`tests/core/util/` (new).

Will not touch: tests/oracles/**, tests/harness/**, r6t, studio_toolsafety_oracle.cpp, theory fixtures internals,
F07 resource files and readers, F09 file moves and target definitions (F08 adds sources to existing targets only),
F10 regex/redaction, F02 spec readers, gated specs/, the ledger file.

## 5. Predecessors

F05 census (caller map, fan-in), F07 seam (path defaults removed first so path helpers are not moved twice).
F09 depends on F08. F33's contamination check (AC06) is shared: F08 provides the planted-contamination fixture for
the helpers it adds.

## 6. Independent oracle and test plan

- AC01: hand-written fixtures: `9223372036854775807`, `9223372036854775808`, `-9223372036854775809`, `1.5` read as
  int, `{"a":1,"a":2}`, bytes `C3 28` and `ED A0 80` inside a string. Expected results typed by hand.
- AC02: fault hook fails at open, write (ENOSPC), flush, rename (EACCES/locked target); after each, the old file's
  sha256 equals the hand-recorded value and no temp file remains; one kill-point test with a child process killed
  between flush and rename.
- AC03: NIST/FIPS 180-4 vectors ("", "abc", the 448-bit and 896-bit messages, one million "a") typed into the test;
  a 300 MiB streamed sparse file compared with a value computed once by the independent oracle
  (tests/oracles/fileformat/sha256.cpp) as a committed golden; unreadable path gives `io.read`, not the empty digest.
- AC04: a tiny test child (separate test executable) that exits 3, sleeps past the timeout, prints malformed JSON,
  and writes 64 MiB to stderr; each run gives the expected kind; memory stays under the cap (out/err truncated with
  `truncated=true`).
- AC05: build the same object from three insertion orders; `dump()` byte-equal to a hand-written expected string;
  an event array keeps its order.
- AC06: an extension of the existing oracle independence checks (cmake/OracleIndependence.cmake,
  tests/governance/r7/test_oracle_allowlist.cmake): a planted include of a new core helper in an oracle source fails
  the check; the repo_check oracle-source link is removed and the check keeps it out.

## 7. Risks

- Output drift: generic vs native path spelling, Python float spelling, FNV basis, CRLF handling. Mitigation: keep
  distinct named variants; golden tests before and after each caller move.
- Durability flush slows saves; measure only in a released window (no timing in the paid window).
- mg_ledger link change must not break the lead's in-flight ledger chore: wait for it to merge.
- Exception-to-Result changes in tools alter exit codes; keep each tool's boundary mapping and test exit codes.
- Scope creep into 159 test helpers and 68 lowercase copies: product and tools only; tests go to F24.

## 8. Proposed MG groupings (one group branch, about 5 features)

1. **Explicit errors and exit-code table**: error convention, ExitCode references, no-throw helpers, migration of
   tools/evidence and repo_check boundary mappings (supports all ACs).
2. **JSON precision and canonical serialization**: uint64/int range refusal, exact int access, raw UTF-8 check,
   isValidUtf8 into core, one Python float repr where mg_core links, ordering tests (AC01, AC05).
3. **Atomic file I/O and paths**: one durable atomic writer with fault hook, byte/text read, generic/native path
   helpers, one containment check, repo-root finder for tools; caller moves (AC02).
4. **Hashing consolidation**: SHA-256 vectors and streaming, `sha256HexLf`, repo_check copies removed, oracle source
   no longer linked into repo_check, CRC-32 one copy, FNV named bases (AC03, AC06).
5. **Bounded process runner**: `runBounded` in mg_platform, mg_evidence_poll moved to it, product popen users moved
   (AC04).
(String helpers `core/text.h` ride with group 3 or 1; they are small.)

## 9. Open questions (recommended default)

1. Where shared helpers live so mg_ledger can use them: extend mg_platform, or a new `mg_util` library? Default:
   extend mg_platform (no new target; it is already Qt-free and linked by mg_ledger).
2. fsync/FlushFileBuffers in every atomic write (slower) or only for project/ledger/evidence files? Default: always;
   the files are small and AC02 asks for intact replacement.
3. AC01 refusals change behavior for out-of-range ints and invalid UTF-8 (today accepted). Treat as approved defect
   fixes under 4A? Default: yes, list them as explicit intentional changes in the spec for PM approval.
4. repo_check exit codes (1 = defects) differ from studio's table: unify? Default: no; document it, because CTest
   relies on the current meaning.
5. Migrate the ~22 copied `{code,message}` error structs now? Default: no; only when F09 touches those headers.
