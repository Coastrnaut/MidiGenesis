# Implementation Plan: Checks batch: governance core (architecture, Qt-free core, privacy, threat model)

**Branch**: `feat/mg-848-checks-gov-core-arch` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/848-mg-848-checks-batch-governance-core-architecture-qt-fre/spec.md`

## Summary

Port the seven governance core guards (`scripts/arch_check.py`, `qt_free_core_check.py`, `qt_forward_decl_check.py`,
`workspace_access_check.py`, `accessibility_claims_check.py`, `provider_privacy_check.py`, `threat_check.py`) to
`mg_repo_check` subcommands (`architecture`, `qt-free-core`, `qt-forward-decl`, `workspace-access`,
`accessibility-claims`, `provider-privacy`, `threat-model`), switch their fifteen CTest registrations to the
subcommands under the same names and pass expressions, fold the three Python harnesses
(`tests/scripts/test_arch_check.py`, `test_threat_check.py`, `test_provider_privacy_check.py`) into planted self-test
cases, prove parity old vs new on the current tree and on every planted fixture, then delete the ten Python files in
the switch commit.

## Technical Context

**Language/Version**: C++20 (MSVC today; portable standard library only), CMake >= 3.25, CTest

**Primary Dependencies**: the MG-836 `mg_repo_check` framework (registry, helpers, `mg_add_repo_check`, the CTest
driver that passes the git file list); the Qt-free `mg::Json` reader; no new library

**Storage**: files only (sources, CMake lists, rules JSON, ADRs, threat register, notice, review, research register)

**Testing**: CTest; planted self-tests inside the subcommands (`--self-test`); fixture roots via `FIXTURE`

**Target Platform**: Windows x64 now; code must stay portable (no Windows-only API)

**Project Type**: repository tooling (one CLI program)

**Performance Goals**: each check under 30 s on the current tree (the Python checks took 1-10 s); each self-test under
the 300 s driver timeout

**Constraints**: Qt-free, offline, no process start from C++, no `cmd`/`powershell`, byte-identical threat model
rendering, same defect lines

**Scale/Scope**: about 1,450 lines of Python checks and 590 lines of harnesses to port; 15 CTest registrations

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; code is portable standard C++20 |
| II Offline, deterministic core | Pass: no network, no provider; mg_core untouched (no src/ change); the Qt-free guard keeps its strength |
| III Modular, safe integrations | Pass: tooling only |
| V Test-first, evidence-backed | Pass: planted self-tests written with the port and seen failing on a broken check; parity record before deletion |
| VI Honest quality | Pass: parity is measured on real runs of both tools |
| VII Provenance, privacy | Pass: no credentials; evidence logs carry no home paths (runs under the slot's out/ folder, temp paths scrubbed) |

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/848-mg-848-checks-batch-governance-core-architecture-qt-fre/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── gov_text.h / gov_text.cpp      # shared helpers of this batch: universal-newline reading, Python sorted(rglob)
│                                   # order, Python str.strip/[:n] on UTF-8, the three C++ comment/string strippers,
│                                   # plant-writer support (no subcommand)
├── architecture.cpp               # subcommand architecture (+ the 41 cases of test_arch_check.py)
├── qt_free_core.cpp               # subcommand qt-free-core (+ its 18 built-in self-test cases, plus one per extra core module)
├── qt_forward_decl.cpp            # subcommand qt-forward-decl (+ the fixture self-test)
├── workspace_access.cpp           # subcommand workspace-access (+ planted cases mirroring the two fixtures)
├── accessibility_claims.cpp       # subcommand accessibility-claims (+ its 12 built-in cases)
├── provider_privacy.cpp           # subcommand provider-privacy (+ the 23 cases of test_provider_privacy_check.py: clean copy, 1 allowed quotation, 21 defects)
└── threat_model.cpp               # subcommand threat-model (+ the 23 cases of test_threat_check.py)
tests/repo_check/
├── batches/r6-272.cmake           # the fifteen registrations of this batch
└── parity/r6-272.json             # parity record
tests/governance/CMakeLists.txt    # old registrations removed (comment pointers left, as MG-836 did)
scripts/guide_facts_check.py       # private verbatim copy of the blanket privacy phrase list (MG-849 ports it later)
docs/architecture/boundaries.md, docs/architecture/dependency-rules.json (note), docs/guides/build.md,
docs/guides/developer-architecture.md, docs/guides/privacy-security.md, docs/guides/provider-operations.md,
docs/mcp/protocol.md               # references to the deleted scripts point at the subcommands
tests/fixtures/qt_forward_decl/*.h.txt, tests/fixtures/workspace/access_negative*/   # comment lines renamed in place
                                   # (same line numbers)
```

## Design

1. **Subcommands** (contract: [contracts/cli.md](contracts/cli.md)). Each mirrors its script's options and output:
   - `architecture`: include rules over the layer folders (walk, Python `sorted(rglob)` order), link edges from every
     `CMakeLists.txt` in the repository file list (git list from the driver, or the pruned walk), transitive closure
     (breadth-first, as the script), construct rules with `allow` and `skip_preprocessor`, ADR sections/status/rule
     lists; rule regexes from `dependency-rules.json` run on `std::regex` (ECMAScript); every current pattern uses only
     constructs ECMAScript shares with Python `re` (checked by a self-test case that compiles every rule pattern).
   - `qt-free-core`: layout from `src/CMakeLists.txt` (MG_CORE_MODULES, the MG_CORE_HEADERS exclusion), the token
     stripper of the script (block/line comments, preprocessor lines kept, raw strings, string and char literals),
     `#include` and `__has_include`, the Qt and network classes with the repository-file exception; exit 2 on layout
     drift. Self-test: copies the real core tree into a temporary folder and runs every injected case of the script.
   - `qt-forward-decl`: the blanking scanner (preprocessor lines with continuations, digit separators, raw strings) and
     the brace-scope stack; self-test on `tests/fixtures/qt_forward_decl/` (bad: exactly the `// EXPECT` lines; good:
     none).
   - `workspace-access`: database patterns in the scanned folders, spliced SQL arguments in the storage adapter
     (balanced-parenthesis argument extraction), the ten contract commands.
   - `accessibility-claims`: the MG-540 claim patterns and negation regex as a private verbatim copy (MG-847 ports the
     review check that owned them), the sentence splitter (whitespace after `.!?`, or a newline) written as a scanner
     because `std::regex` has no lookbehind, exempt sections, quoted mentions, `tr("...")` strings.
   - `provider-privacy`: notice and review rules, blanket phrases with attribution and register sources, the research
     register reader (one file per entry, legacy `sources.json` accepted, as the Python shim), e-mail/profile/key
     guards.
   - `threat-model [--write]`: register validation, registered test discovery (CMake lists, `tests/*.cmake`,
     `tests/repo_check/**/*.cmake`, `mg_add_qtest`, QtTest stems with `::function`), byte-identical model rendering,
     STALE check or `--write`, surface policy with the shell-string rule and allowlist use.
2. **Python-compatible text model** (`gov_text.h`): files read as bytes with universal newlines where the script read
   whole text; `splitLines` (Python `str.splitlines`) for line loops; Python `str.strip()` and `[:n]` slicing count
   code points, so defect excerpts are cut on UTF-8 code points with Unicode whitespace stripped; `sorted(Path)` on
   Windows compares path parts case-insensitively, so listings sort by lower-cased parts; glob `*.md` matches
   case-insensitively (Windows `pathlib`).
3. **Planted self-tests** fold in every harness case. A hidden option `--plant DIR` writes every planted case of a
   subcommand to `DIR/<case>/` (copying the real rules, ADRs, notice, review, register or core tree from `--root` where
   the harness did), so the parity driver runs old and new on exactly the same fixtures. `--self-test` runs the same
   plants in temporary folders and checks the harness's expectation (exit code and needles). Pass lines kept:
   `self-test: OK` (Qt-free core, forward declarations: the framework line `<name> self-test: OK (N cases)` contains
   it), `accessibility claims selftest: all N claims detected, M allowed texts accepted`,
   `provider privacy selftest: all N defects detected`.
4. **Registrations** (`tests/repo_check/batches/r6-272.cmake`): the fifteen names through `mg_add_repo_check` with the
   old pass expressions; `governance.workspace_access_negative` and `_negative_sql` use `FIXTURE` with the fixture
   folders (`WILL_FAIL` and the two-line pass expression as before); the `_negative` tests of the three folded
   harnesses run `--self-test`. The old harness tests had no pass expression (unittest exit code); their replacements
   pass on exit 0 of the self-test, which fails when any planted case is not detected.
5. **Callers outside the batch**: `scripts/guide_facts_check.py` loaded `BLANKET` from the provider privacy script by
   file path (falling back to a five-phrase list when missing); it gets a private verbatim copy of the 35 phrases, so
   its verdicts stay equal. `scripts/accessibility_claims_check.py` itself is modified by MG-847 (private claim
   patterns); this batch deletes it.
6. **Parity**: `.autonomy/evidence/MG-848/parity_run.py` (evidence only, `python -I`, run before deletion with the old
   scripts present) runs old and new on the current tree and on every `--plant` fixture, plus the two workspace
   fixtures, compares exit codes and sorted defect lines, compares the rendered threat model bytes, and writes
   `parity.md` and `tests/repo_check/parity/r6-272.json`. All runs happen under the slot's `out/` folder; printed
   temporary roots are replaced by `<root>` before anything is written.
7. **Guard strength**: the configure-time `mg_core` link check (src/CMakeLists.txt) is not touched. A red check before
   the switch (planted `#include <QString>` in a core file of a copied tree, and a planted core link to Qt) shows both
   `qt-free-core` and `architecture` failing, recorded in `red-planted.log`.

## Assumptions

- `\w`, `\s` and `\b` in the rule regexes follow ECMAScript ASCII semantics; the sources the rules scan are ASCII in
  the matched constructs. A non-ASCII input that changes a verdict would show in the parity run.
- The threat model header keeps naming the old generator command (byte-identical output); the STALE line keeps
  "run with --write".
- The three Python harnesses had no pass expression; their replacements keep exit-code semantics (pass on 0).
- `--plant` is an evidence aid (undocumented in guides) like MG-844's.
- Docs under docs/lab (research-owned) that name the deleted scripts are left to the research session, as after
  MG-844; engineering docs outside docs/lab are updated here.
- Comments in src/ and include/ that name the deleted scripts stay (src/ is outside this feature's boundary).

## Known issues

- Comments in `include/midigenesis/qt/provider_factory.h`, `include/midigenesis/workspace/commands.h`,
  `src/CMakeLists.txt` and `src/workspace_qt/sqlite_store.cpp` name the deleted scripts until a src change touches
  them.
- The generated threat model names the deleted script in its header until a later feature regenerates it with a new
  header.
- Analyze C1 (LOW): the inert-future-layer edge case has no task of its own; T004 ports the rule loop unchanged.
