# Implementation Plan: Checks batch: docs check, MGL grammar, release docs and online-offer docs

**Branch**: `feat/mg-853-checks-docs-mgl-release` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/853-mg-853-checks-batch-docs-check-mgl-grammar-release-docs/spec.md`

## Summary

Port the four documentation checks (`scripts/docs_check.py`, `scripts/check_mgl_grammar_doc.py`,
`scripts/release_docs_check.py`, `scripts/online_offer_docs_check.py`) to `mg_repo_check` subcommands (`docs-check`,
`mgl-grammar-doc`, `release-docs`, `online-offer-docs`), switch their eight CTest registrations to the subcommands under
the same names, pass expressions and timeouts, fold the Python harness `tests/scripts/test_docs_check.py`
(`docs.check_negative`) into planted cases of `docs-check --self-test`, prove parity old vs new on the current tree and
on every planted fixture, then delete the five Python files in the switch commit.

`mg_repo_check` starts no process (MG-836 rule). The two checks that run product tools (`docs-check`,
`mgl-grammar-doc`) therefore use a job protocol: a `cmake -P` driver runs the program runs the subcommand asks for with
`execute_process`, and the subcommand compares the captured exit codes, output and written files.

## Technical Context

**Language/Version**: C++20 (MSVC today; portable standard library only), CMake >= 3.25, CTest

**Primary Dependencies**: the MG-836 `mg_repo_check` framework (registry, helpers, `mg_add_repo_check`, the git file
list driver, `governance.r6_repo_check_batch_parity`); the Qt-free `mg::Json` reader and `mg::sha256Hex` of mg_core;
helpers of earlier batches (`checks/a11y_text.h` regex conveniences, `checks/pystyle.h` text helpers); no new library

**Storage**: files only (Markdown documents, the lexer source, CMake lists, the ledger, the samples manifest)

**Testing**: CTest; planted self-tests inside the subcommands (`--self-test`); a job driver for program runs

**Target Platform**: Windows x64 now; code must stay portable (no Windows-only API)

**Project Type**: repository tooling (one CLI program plus one CMake script driver)

**Performance Goals**: each test within its old timeout (docs.check 900 s, the grammar tests 300 s, release docs
default/300 s, online offer 60 s); today they take 0.2-12 s

**Constraints**: Qt-free, offline, no process start from C++, no `cmd`/`powershell`, same defect lines, committed
samples and generated pages unchanged

**Scale/Scope**: about 1,070 lines of Python checks and 170 lines of harness; 8 CTest registrations

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; code is portable standard C++20 and CMake |
| II Offline, deterministic core | Pass: no network, no provider; mg_core untouched (no src/ change) |
| III Modular, safe integrations | Pass: tooling only; the driver runs only the locally built tools named by the test |
| V Test-first, evidence-backed | Pass: planted self-tests written with the port and seen failing on a broken check; parity record before deletion |
| VI Honest quality | Pass: parity is measured on real runs of both tools |
| VII Provenance, privacy | Pass: no credentials; evidence logs carry no home paths (runs under the slot's out/ folder, paths scrubbed) |

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/853-mg-853-checks-batch-docs-check-mgl-grammar-release-docs/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/requirements.md, checklists/build.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── r6_277_jobs.h            # job protocol shared by docs-check and mgl-grammar-doc (header-only, batch-local)
├── docs_check.cpp           # docs-check (was scripts/docs_check.py + tests/scripts/test_docs_check.py)
├── mgl_grammar_doc.cpp      # mgl-grammar-doc (was scripts/check_mgl_grammar_doc.py)
├── release_docs.cpp         # release-docs (was scripts/release_docs_check.py)
└── online_offer_docs.cpp    # online-offer-docs (was scripts/online_offer_docs_check.py)
tests/repo_check/
├── batches/r6-277.cmake     # the eight registrations
├── drivers/r6-277-jobs.cmake  # cmake -P job driver (execute_process)
└── parity/r6-277.json       # parity record
tests/governance/CMakeLists.txt, tests/round4_online.cmake   # old registrations removed (pointer comments)
README.md, docs/guides/tutorial.md, docs/mgl/grammar.md, docs/samples/README.md, .specify/memory/constitution.md
                             # references to the deleted scripts now name the subcommands
```

## Design

### Job protocol (FR-003)

- The driver `tests/repo_check/drivers/r6-277-jobs.cmake` takes `MG_RC_EXE`, `MG_RC_CHECK`, `MG_RC_ROOT`, `MG_RC_WORK`
  and the arguments (`MG_RC_ARGC`, `MG_RC_ARG0..N`, one per variable as in RepoCheckDriver.cmake). It empties
  `MG_RC_WORK`, then loops over rounds 0..99: run `mg_repo_check <check> --root R --work W --round N <args>`.
- Exit 3 (new, protocol only) means "jobs pending": the program wrote `W/round-N/jobs.json`
  (`{"jobs":[{"id","cwd","argv":[...],"stdin","timeout"}]}`). The driver runs each job in order with
  `execute_process(COMMAND ... WORKING_DIRECTORY cwd INPUT_FILE stdin-or-empty-file OUTPUT_FILE W/results/<id>.out
  ERROR_FILE W/results/<id>.err TIMEOUT t RESULT_VARIABLE rc)` and writes `rc` to `W/results/<id>.rc` (an integer or
  the CMake timeout/start-failure text). A `;` inside an argument is escaped (`\;`) before the list is built.
- Any other exit ends the loop: 0 passes, anything else fails the test (`message(FATAL_ERROR)`), exactly like
  RepoCheckDriver.cmake. The program's stdout reaches CTest, so the pass expressions match the same lines.
- Inside the program a check asks for a job by a deterministic id. If `W/results/<id>.rc` exists the result is
  returned; otherwise the job is queued (its scratch folder prepared once) and evaluation of that branch stops. After a
  pass with queued jobs the program writes the jobs file, prints nothing else and exits 3; defects of an incomplete pass
  are discarded. Pagination of `tools/list` and multi-step self-tests fall out of this (later ids are only asked once
  earlier results exist).
- Without `--work` a check that needs a program run exits 2 (`<check>: program runs need the CMake driver (--work)`).

### docs-check (was docs_check.py)

- Options as before: `--midigenesis EXE` (required), `--mcp`, `--metric-tool`, `--program`, `--ws`, `--only`,
  `--write-samples`, plus `--root`/`--work`/`--round` and `--self-test`. Tool paths that are not files: exit 2
  `docs check: tool not found: <arg>`; unknown sections: exit 2 with the old message.
- Sections and defect classes unchanged: examples (`DRIFT`, `EXIT`, `FOREIGN`), counts (`COUNT`, `COUNT-KIND`),
  generated (`GENERATED`), models (`MODEL`, term list tools/repo_check/data/removed-model-terms.txt), links (`LINK`,
  `ANCHOR`), samples (`SAMPLE`). Document list: Markdown files under the six doc folders plus README.md and
  examples/README.md, sorted like Python `sorted(set(Path))` on Windows (case-folded parts).
- Examples: each `mg-verify` block gets one scratch folder under `W` with copies of examples/ and docs/samples/ (as
  `examples/`, `samples/`); its steps are queued in order (a step after a statically failing step, i.e. split error or
  foreign/unsupplied tool, is not queued); evaluation stops at the first failing step as before, so later results are
  ignored. Command splitting reproduces `shlex.split(posix=True)` including its `No closing quotation` and
  `No escaped character` errors. Output = stdout + "\n" + stderr, CRLF to LF, each line stripped; `...` wildcard and
  in-order matching as before; a CMake timeout result is reported as `EXIT ... timeout after 300s`.
- Counts: same commands (`catalog`, `presets`, `mgl coverage`, metric tool `write-docs <dir>` then
  `metric-catalog.md`, MCP `initialize` + `tools/list` over stdin with nextCursor pagination); each kind is asked once.
- Generated: `midigenesis mgl examples|coverage|schema --out <scratch>/page`, compared with CRLF normalised.
- Samples: the manifest rules, sizes and SHA-256 as before; `--write-samples` writes the regenerated bytes and the
  manifest (`json.dumps(indent=2)` layout) and the committed files stay byte-identical when nothing changed.
- Self-test (folds tests/scripts/test_docs_check.py): round 0 asks the product for the strategy row count, the two
  generated pages and the sample; then the clean tree and the eleven planted trees are written under `W/self/` and
  checked with the same checker (job ids prefixed per tree); the missing-tool case exits 2 in-process. Prints
  `docs check selftest: all 12 defects detected`.

### mgl-grammar-doc (was check_mgl_grammar_doc.py)

- G1/G2 in-process as before. G3: each fenced `mgl` example is written to `W/<ns>/example_<i>.mgl` (LF) and a job
  `midigenesis mgl validate <file>` (timeout 120 s) is queued; exit != 0 gives the old `ERROR G3` line with the first
  three output lines. `--self-test` runs the four planted cases (G1, G2 invented row, G2 missing row, G3) with job ids
  per case and prints `mgl grammar doc selftest: all 4 defects detected`. Exit 2 on unreadable lexer/doc or no
  kKeywords list.

### release-docs (was release_docs_check.py, MG-865 version with cmake/owner/ paths)

- In-process port of rules QT, OD, OWN, CLM, RDM, PRV with the same regular expressions (ECMAScript via
  `a11y_text.h` compile helpers; `\b` and `(?i)` handled as before) and the same messages; missing input exit 2
  `release docs: missing input <rel>`.
- `--self-test` keeps all 21 cases (19 planted defects, the allowed clean-VM claim with a recorded MG-123 pass, the
  missing packaging document) on copies of the live files under a temporary tree; prints
  `release docs selftest: all 21 defects detected`.

### online-offer-docs (was online_offer_docs_check.py)

- Same five files, statement lists, whitespace flattening and the forbidden-claim regex; same `FAIL:` lines and
  summary. `--plant DIR` is not needed; parity uses copies of the root with planted edits.

### Registrations (FR-004)

- `tests/repo_check/batches/r6-277.cmake`: `governance.release_docs`, `governance.release_docs_negative`,
  `docs.online_offer_policy` through `mg_add_repo_check` (same pass expressions; the release check had no own timeout
  and gets the framework's 300 s, its negative test keeps 300 s, the online-offer test keeps 60 s). `docs.check`, `docs.check_negative`,
  `docs.mgl_grammar_complete`, `docs.mgl_grammar_complete_negative` through a batch-local function that registers the
  job driver with the tool paths as generator expressions and appends `<name>\t<check>` to
  `MG_REPO_CHECK_REGISTRATIONS`. docs.check keeps TIMEOUT 900, its PATH/QT_PLUGIN_PATH environment and the `--ws`
  argument only when the target exists; docs.check_negative keeps TIMEOUT 900.
- The old blocks in tests/governance/CMakeLists.txt and tests/round4_online.cmake become one-line pointer comments.

### Parity (FR-006)

- `.autonomy/evidence/MG-853/parity_run.py` (an evidence tool, not product tooling) runs each Python script from the
  base revision and the new subcommand (through the driver where program runs are needed) on the current tree and on
  every planted case under `out/mg853/parity`; it records exit codes, defect lines (sorted, scratch paths replaced by
  `<SCRATCH>`), the summary lines and digests in parity.md and writes tests/repo_check/parity/r6-277.json.
- Planted cases: docs-check, the 11 harness plants + clean + missing tool (Python harness trees, run with both
  checkers); mgl-grammar-doc, the 4 self-test plants; release-docs, the 21 self-test cases; online-offer-docs, a
  missing statement per file and an outdated claim.

## Assumptions

- Python's Unicode whitespace and case rules are reproduced on ASCII (the documents are ASCII where it matters), as in
  earlier batches.
- The MCP server does not paginate today; the pagination loop is kept for fidelity.
- Exit code 3 is used only between `mg_repo_check` and its job driver; it never reaches CTest.
- The job working folder is `<build>/repo_check/<test name>/`, emptied at the start of every run (gitignored build tree).
- Documents naming the old scripts are updated to name the CTest and subcommand; no ledger record digests them.

## Known issues

- The prompt's count-check regex is a prefix match: it lists the seven named tests plus `docs.check_negative` (the
  folded harness test, which keeps its name), so `Total Tests:` is 8, not 7. All eight belong to this batch and must
  pass; the anchored list of the seven named tests gives 7.
- Analyze LOW U1: the Python baseline of T002 stays in the slot's out/ folder; parity.md is the committed record.
