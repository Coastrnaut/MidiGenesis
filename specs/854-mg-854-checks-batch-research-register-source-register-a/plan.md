# Implementation Plan: Checks batch: research register, source register and research review

**Branch**: `feat/mg-854-checks-research-register` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/854-mg-854-checks-batch-research-register-source-register-a/spec.md`

## Summary

Port four Python checks into `mg_repo_check` subcommands: `research-register` (scripts/research_check.py),
`source-register` (scripts/source_register_check.py), `research-review` (scripts/research_review_check.py) and
`protocol` (scripts/protocol_check.py, actions `check`, `freeze`, `manifest`). The four harnesses
(tests/scripts/test_research_check.py, test_source_register_check.py, test_research_review_check.py,
test_protocol_check.py) become the subcommands' `--self-test` planted cases; the two temporary-git-repository cases of
the source register harness become a `cmake -P` driver (`tests/repo_check/r6-278/merge_driver.cmake`) that also runs
the `source-register --self-test`. The 7 registrations move under unchanged names into
`tests/repo_check/batches/r6-278.cmake`; the parity record is `tests/repo_check/parity/r6-278.json`, with the full
lines in `.autonomy/evidence/MG-854/parity.md`. Every subcommand gets `--plant DIR`, which writes the planted cases as
trees that both the Python original and the subcommand run on during the parity run.

## Technical Context

**Language/Version**: C++20 (MSVC, portable standard library only), CMake script mode for the merge driver
**Primary Dependencies**: mg_repo_check framework (MG-836); header helpers `helpers/py_json.h` (order-keeping JSON,
json.dumps, Python strip/split), `helpers/source_register.h` (MG-850 register reader), `checks/r6_274_text.h` (cells,
sections, regex findall, planted-root writer); the SHA-256 of `tests/oracles/fileformat/sha256.cpp` already linked into
mg_repo_check (MG-862)
**Storage**: files only (register JSON files, Markdown view, review note, archived plan, protocol JSON files)
**Testing**: CTest (`mg_add_repo_check`; one driver test), planted self-test cases, parity runner (Python, run once for
evidence under the slot's out/ folder, never committed or registered)
**Target Platform**: Windows x64 now; the code is portable (no Win32, cmd, powershell)
**Project Type**: repository tooling (tools/repo_check)
**Performance Goals**: each check under 10 s; each self-test under 60 s
**Constraints**: Qt-free, offline, no process start in C++, no download, identical verdicts and lines
**Scale/Scope**: 4 checks, 7 CTest names, about 130 planted cases

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets; no WSL/MinGW. PASS.
- II Offline, deterministic core: no network, no provider, mg_core untouched (no src/ or include/ change). PASS.
- III Modular: one source file per check, self-registering; shared edits limited to the include line of
  tests/governance/CMakeLists.txt and the removed registrations. PASS.
- V Test-first: planted cases come from the harness lists and are confirmed failing (red) before the check body is
  complete; parity before deletion. PASS.
- VI Honest claims: verdicts compared by digest on every case; deviations listed. PASS.
- VII Privacy: no home path or credential in evidence; parity trees under the slot's out/. PASS.
- Owner rule C++ first (2026-12-04): four scripts and four harnesses removed; the register reader shim stays for its
  out-of-batch importers (Assumption A2). PASS with documented exception.

## Project Structure

### Documentation (this feature)

```text
specs/854-mg-854-checks-batch-research-register-source-register-a/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/research_register.cpp   research-register (+ --self-test, --plant DIR)
tools/repo_check/checks/source_register.cpp     source-register (+ --self-test, --plant DIR)
tools/repo_check/checks/research_review.cpp     research-review (+ --self-test, --plant DIR)
tools/repo_check/checks/protocol.cpp            protocol check|freeze|manifest (+ --self-test, --plant DIR)
tests/repo_check/batches/r6-278.cmake           the 7 registrations
tests/repo_check/r6-278/merge_driver.cmake      self-test + the two temporary git repository merge cases
tests/repo_check/parity/r6-278.json             parity record
removed: scripts/research_check.py, scripts/source_register_check.py, scripts/research_review_check.py,
         scripts/protocol_check.py, tests/scripts/test_research_check.py, tests/scripts/test_source_register_check.py,
         tests/scripts/test_research_review_check.py, tests/scripts/test_protocol_check.py,
         scripts/source_register_replay.py (Assumption A3), tests/round3_research.cmake (its only registrations
         move; the include in tests/governance/CMakeLists.txt is dropped)
docs updated: docs/lab/engineering/protocol/{protocol.md,human-evidence.json,human-study/README.md,
         human-study/status.json,preregistration-v2.json} (freeze command), .gitattributes comment
```

## Design

### research-register

Same rules, lines and order as research_check.py `check()` and `check_register_md()`: required fields, id/DOI/URL/date
regexes, categories, levels, informs against the allowed set MG-137..MG-<last>, duplicate ids and DOIs (DOI keys
lower-cased), feature map coverage for MG-137..MG-301 plus present Round 3-6 keys, informs/feature-map consistency,
excluded list, forbidden clearance phrases in any string field, and the Markdown drift check (`**S###**` ids and
`| MG-### |` rows). `<last>` = 827 + number of distinct ids in the `amendments` spans (`first`..`last`) of
docs/lab/engineering/rounds/round6/id-map.json (MG_ID_MAP_PATH overrides the path, as in ledger.py). Options `--file`
(register path; loaded with `sreg::loadRegister`) and `--register` (Markdown; default only when `--file` is omitted).
Exit 2 on an unreadable file prints `ERROR cannot read <path>: <reason>`. Python dict iteration order is kept by the
order-keeping JSON value (Counter order = first occurrence). `--self-test`: the live check (exit 0 and
`165/165 features covered`) plus the 39 harness cases on in-memory copies (`check()` called directly) and, for the file
cases (missing file, invalid JSON, Markdown drift files), a TempTree. Summary line
`research register selftest: N/N cases passed`.

### source-register

Same rules and messages as source_register_check.py: JSONL records, legacy records (id-line numbers), one-file-per-entry
records (paths), `check_records`, `validate_markdown_text`, `norm_doi`, `arxiv_id` (the two regexes, case-insensitive),
`norm_title` (A1), Report lines `<SEVERITY> <rule>: <detail>`, `--format json` (json.dumps indent=1 of
`{errors, warnings, findings}`), `--strict`. Usage errors print `ERROR usage: ...` and I/O errors `ERROR io: ...` on
stderr, exit 2. The JSON decode messages come from `py::loads` (`Extra data`, `Expecting value`, ... with line and
column); `repr()` of an id via `py::reprString`/`py::repr`. `--self-test` (the framework flag): the 23 built-in
fixtures plus the harness cases (directory layout incl. `--strict` and legacy-beside, JSON output, every Markdown
fixture through a file, CRLF, missing path, bad argument, reader agreement over the research folder / register folder
/ legacy file, canonical committed files). Its line `source register selftest: N/N cases passed`.

### research-review

Same rules, ERROR lines and summary as research_review_check.py (`norm_url`, sections, first table, plan section-3
URLs, decision map, independent review, clearance over `json.dumps(s, ensure_ascii=False).lower()`). Options
`--sources`, `--review`, `--plan`. `--self-test`: the 20 mutations of the former suite, line
`research review negative: 20/20 mutations rejected, 0 failures`.

### protocol

Positional action `check` | `freeze VERSION [--by NAME]` | `manifest FILE`; `--root` comes from the framework. Same
PROTOCOL/MANIFEST/REFUSED lines, counts and the `protocol clean (...)` and `manifest valid (...)` lines. Loader reads
UTF-8 with an optional BOM (utf-8-sig); `ProtocolError` → `error: cannot read <p>: <reason>` exit 2; a missing key or
wrong type → `error: malformed protocol data: <what>` exit 2 (py::Error from the accessors). sha256 over LF-normalised
bytes (CRLF → LF only). Leak scan: tuning paths (file or recursive folder, sorted), excluding the holdout file and every
preregistration file; id match with word boundaries (ASCII word characters plus every non-ASCII byte), text match on
`" ".join(lower().split())`. `freeze` rewrites index.json as json.dumps(indent=2) + "\n" (ASCII escapes) with
`status`, `sha256`, `frozen_utc` (UTC `%Y-%m-%dT%H:%M:%SZ` from std::chrono) and `frozen_by` updated in place. `{frac:.2f}`
via `py::fixed`; a float `min_holdout_fraction` printed with `py::floatRepr`. `--self-test`: the 25 harness cases on
TempTrees, line `protocol selftest: N/N cases passed`.

### Registrations (tests/repo_check/batches/r6-278.cmake)

| CTest | Command | Pass expression |
|---|---|---|
| governance.research_register | research-register --self-test | `research register selftest: [0-9]+/[0-9]+ cases passed` |
| governance.source_register_duplicates | source-register | `source register: 0 errors, [0-9]+ warnings` (LABELS governance) |
| governance.source_register_negative | merge_driver.cmake (self-test + git cases) | `source register merge cases: OK` (LABELS governance, TIMEOUT 300) |
| research.review_gate | research-review | the former expression |
| research.review_gate_negative | research-review --self-test | `research review negative: [0-9]+/[0-9]+ mutations rejected, 0 failures` |
| governance.protocol | protocol check | `protocol clean` |
| governance.protocol_negative | protocol --self-test | `protocol selftest: [0-9]+/[0-9]+ cases passed` |

The driver test appends `governance.source_register_negative\tsource-register` to MG_REPO_CHECK_REGISTRATIONS like
the r6-274 guide driver. Old Python tests had no pass expression for governance.protocol and the two harness tests
(exit code only); adding one is stricter, never looser.

### Parity run

`--plant DIR` writes one folder per planted case (the files the case changes plus the legacy or register inputs).
The runner (out/mg854-parity/run.py, not committed) runs the Python original and the subcommand on each folder with the
same arguments, compares exit code, defect count and the first 16 hex digits of the sha256 of the sorted defect lines
(summary lines excluded), and writes parity.md (paths shown relative to the slot) and the r6-278.json record. Self-test
cases compare the exit codes of the former harness and the new `--self-test`.

## Assumptions

- A1 Title folding: Python's NFKC + casefold + `\w` classes are reproduced for ASCII, Latin-1, Latin Extended-A, Greek
  and Cyrillic letters (case pairs, ß → ss), the ligatures U+FB00..U+FB06 and fullwidth ASCII (U+FF01..U+FF5E);
  combining marks after a base letter are not composed. The live register has one non-ASCII title character (ö),
  covered. Non-ASCII code points outside punctuation and symbol blocks count as word characters.
- A2 scripts/source_register.py stays (MG-850 decision): research_backlog.py and workspace_adr_check.py still import it.
- A8 One C++ register reader (reversible lead decision): `sreg::loadSources` in helpers/source_register.h replaces
  MG-851's `gov::loadSources` (checks/source_register.h, deleted); provider_privacy.cpp and evaluation_protocol.cpp
  switch to it. Proof: the recorded R6-272 provider-privacy and R6-275 evaluation-protocol verdicts are replayed
  (out/mg854-reader/replay.py, not committed; log in .autonomy/evidence/MG-854/reader-consolidation.log, 52/52).
- A3 scripts/source_register_replay.py (RP-174 one-off replay, no caller, no test, inventory row "MOVE, no callers")
  imports the deleted validator; it is retired with it in the switch commit (reversible: it stays in git history).
- A4 Text inputs are matched with byte semantics where the Python regexes use ASCII classes; Python's `str.lower()` is
  reproduced for ASCII (the review, plan and protocol inputs are ASCII outside titles; parity verifies).
- A5 JSON column numbers in parse messages count bytes; Python counts code points (identical for ASCII lines, the only
  planted parse cases).
- A6 Pass expressions are added where the old test had only an exit code; they match the new summary lines.
- A7 The stale comments mentioning scripts/protocol_check.py in include/midigenesis/evolution/comparative_benchmark.h and
  tests/unit/test_comparative_benchmark.cpp stay (no product or unit source change in this batch).

## Known issues

- The source_register.py converter CLI (`to-dir`, `from-dir`, `roundtrip`) loses its round-trip test with the harness;
  the reader itself stays exercised by its importers' tests and the C++ reader's canonical-files check.
- protocol: an unreadable frozen preregistration or holdout file was an uncaught Python traceback (exit 1); the C++
  check reports it as `error: cannot read ...` (exit 2), like every other unreadable input. No committed or planted
  case reaches it.
- argparse choice messages follow the local Python 3.12 form (`choose from text, json`, no quotes); parity verified it.
## Complexity Tracking

None.
