# Implementation Plan: morph_stdio schemas and argument checks behind studio commands

**Branch**: `feat/mg-3698-morph-stdio` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3698-mg-3698-morph-stdio-schemas-cpp/spec.md`

## Summary

The review stdio adapter, `scripts/experiments/review/morph_stdio.py`, holds five tool-schema literals and the argument
checks of six tools. They move into a Qt-free C++ module behind `midigenesis review-stdio tools|check`. The adapter
keeps the stdio loop, the dispatch, `native()` and the calls into the other review modules.

Equality is shown in two ways:
- a one-time old-against-new byte comparison of reply lines on planted requests, recorded in
  [quickstart.md](quickstart.md);
- two lasting tests:
  - core.review_stdio checks the C++ rules on planted cases with the exact texts;
  - core.review_stdio_parity runs planted requests through the adapter and compares the reply lines with replies
    recorded from the old adapter.

## Technical Context

**Language/Version**: C++20 (MSVC, the repo presets). Python 3.12 only for the thinned adapter and its parity script,
both in scripts/experiments.

**Primary Dependencies**: mg_core (`mg::Result`). The C++ side has no Qt and no network. It has its own small
order-preserving JSON reader, because `mg::Json` sorts keys.

**Storage**: none. Recorded replies are a test fixture: `scripts/experiments/review/tests/review_stdio_parity.jsonl`.

**Testing**: CTest. core.review_stdio is a mg_core_tests program. core.review_stdio_parity is a Python test,
registered next to core.experiment_contract. Unchanged: mcp.chart_cli_parity, core.experiment_contract,
core.experiment_entry_points, cli.morph_score_batch, and the hand-run review scripts.

**Target Platform**: Windows x64 for runs of record. The code is portable C++, and the Python test is registered where
the review package is (windows_only.cmake).

**Project Type**: CLI command and library module.

**Performance Goals**: One extra short `midigenesis` process per tools/call, and one per adapter for tools/list (still
cached). Each takes well under 1 s, while a morph call runs for seconds.

**Constraints**:
- Replies are byte-identical.
- No Qt in mg_core.
- No change to experiment.py (slot-3's MG-3696 slice 1).
- No change to the native tools.

**Scale/Scope**: 6 tools, about 35 refusal rules, 1 listing.

## Constitution Check

- I (Native toolchains): C++ and CMake. The Python stays in scripts/experiments and gets shorter. Pass.
- II (Offline, deterministic core): the module is pure and has no I/O except stdin and stdout in the CLI. Pass.
- III (Modular, safe integrations): no new provider or network. The adapter's no-client-path rules are unchanged.
  Pass.
- IV (MIDI correctness): no MIDI path changes. Pass.
- V (Proportionate verification): the feature tests are listed above, plus targeted tests and the product guards,
  because CMake changes. Pass.
- VI (Honest claims): the one ordering note (research R4) is stated, not hidden. Pass.
- VII (Provenance and license): no copied material. Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3698-mg-3698-morph-stdio-schemas-cpp/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/review-stdio.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/review_stdio.h   # listing + check API
src/orchestration/review_stdio.cpp                 # ordered JSON reader, schemas, rules
src/cli/review_stdio_cli.cpp                       # `midigenesis review-stdio tools|check`
src/cli/main.cpp                                   # dispatch + usage line
src/CMakeLists.txt                                 # add the CLI source
scripts/experiments/review/morph_stdio.py          # thinned: loop, dispatch, native(), calls
scripts/experiments/review/tests/review_stdio_parity_test.py + review_stdio_parity.jsonl
tests/core_standalone/review_stdio_check.cpp       # core.review_stdio
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt  # registration
docs/cli/README.md                                 # one paragraph on the command
```

**Structure Decision**:
- The module goes in `orchestration`, beside the factory code that the CLI already links.
- The CLI file follows the envelope_cli pattern: one entry function, exit codes 0, 1 and 2.

## Kept in Python (listed per FR-005)

| Path | Why it stays |
|---|---|
| stdio loop, request parse (`unique`), JSON-RPC replies, `respond` dispatch | Owns the transport; ledger scope keeps it |
| morph-with-edits count check in the dispatch | Its errors for non-dict arguments (TypeError texts from indexing) come from Python built-ins |
| generator.describe `set(args)!={"strategy"}` and `dict(args, ...)` | Same: a list argument gives Python's dict() text |
| `native()` and `BIN_DIR` | Transport; tests import it |
| `alnum` facts | Python's Unicode `str.isalnum` |
| opportunities' `args[...]` KeyErrors | They come from the call into inspect, not a check |
| suggest "-"/NUL selector rule | It runs after the base64 decode, whose binascii error must come first |
| compare_inline `dict(plan)`, audio/profiles rule | `dict()` of a list or string gives Python texts |
| compare_inline `public_tools()` call before the checks | Keeps native discovery errors first (clarification 4) |
| chart.experiment `import experiment`, plan handling, the regex call on `run_id` | The import comes first. A non-string run_id gives Python's TypeError text. Plans belong to slice 1 and experiment.py |
| all calls into morph, catalog_review, deliver_review, review_summary, experiment | Slices 2 and 4 |

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Own ordered JSON reader | First-invalid-field order, int/float distinction, NaN and lone surrogates must match Python | `mg::Json` sorts keys and rejects NaN |
