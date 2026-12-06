# Implementation Plan: LLM-plan diagnostic taxonomy from stored Round 5 attempts

**Branch**: `feat/mg-739-760-diag-boundary` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/739-mg-739-llm-plan-diagnostic-taxonomy-from-stored-round-5/spec.md`

## Summary

Add a `taxonomy` command to the R6-220 recorded-plan corpus loader (`scripts/experiments/corpus.py`, the single reader
of recorded LLM data) that iterates the loader's records, reads the diagnostic fields of each record, parses every
diagnostic line into code and locator, assigns turn kind and next-turn disposition, joins codes to the R6-169 registry
(`docs/mgl/grammar/diagnostics.json`) and writes a deterministic taxonomy JSON and Markdown report. Two governance tests
run it on a planted fixture root (counts, determinism, unregistered codes, loader refusal) and on planted canary records
(refusal, no leak, committed report scan). Governance-only: Python, standard library, `python -I`; no C++, no src/.

## Technical Context

**Language/Version**: Python 3 (standard library only), run with `python -I`

**Primary Dependencies**: `scripts/experiments/corpus.py` (R6-220 loader, MG-664); registry `docs/mgl/grammar/diagnostics.json` (R6-169, MG-735)

**Storage**: files only: recorded evidence (read-only, local), outputs `tests/r6/mgl/taxonomy/taxonomy.json` (fixture run) and `docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md` plus `docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json` (real-data run)

**Testing**: CTest `governance.r6_mgl_mine_diagnostics`, `governance.r6_mgl_mine_diagnostics_redaction` (stdlib unittest scripts under `tests/r6/mgl/taxonomy/`, exit code decides; no PASS_REGULAR_EXPRESSION)

**Target Platform**: Windows x64 developer and gate machines

**Project Type**: experiment and paper-evidence pipeline script (scripts/experiments)

**Performance Goals**: full real-data run under 30 s

**Constraints**: offline, 0 USD, no provider call, no network import; only redacted fields read; no free message text or MGL text in outputs; deterministic bytes

**Scale/Scope**: about 1,000 loader records (15 sources) plus 4-8 P1 rows; 219 registry codes

## Constitution Check

- I toolchain: Python is allowed only in the experiment and paper-evidence pipeline (`scripts/experiments/`); this adds to
  an existing file (corpus.py) per the CLAUDE.md rule PASS. II offline deterministic: no I/O beyond reading listed files,
  sorted output, no timestamps PASS. III/IV engines and MIDI untouched PASS. V test-first: the two named tests are
  written and registered before the command and fail first PASS. VI honest claims: n per cell, observational, never a
  rate claim; unregistered codes listed, never joined PASS. VII provenance/privacy: recorded data only, labelled
  `recorded <model> <date>`; codes and locators only; canary refusal PASS. Qt-free core untouched (no src/). Post-design
  re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/739-mg-739-llm-plan-diagnostic-taxonomy-from-stored-round-5/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/taxonomy-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/corpus.py                 # + taxonomy command (mine, render, check)
tests/r6/mgl/taxonomy/test_mine_diagnostics.py            # governance.r6_mgl_mine_diagnostics
tests/r6/mgl/taxonomy/test_mine_diagnostics_redaction.py  # governance.r6_mgl_mine_diagnostics_redaction
tests/r6/mgl/taxonomy/fixture.py              # planted fixture root builder (shared by both tests)
tests/r6/mgl/taxonomy/taxonomy.json           # committed fixture-run output (byte-compared)
tests/governance/CMakeLists.txt               # two add_test lines
tests/fixtures/pins-manifest.json             # pin rule for tests/r6/mgl/taxonomy/*.json (class input)
docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md           # real-data report
docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json # real-data table
```

**Structure Decision**: one command in the existing loader file (single-reader rule of MG-664: no other
scripts/experiments file names the evidence tree); tests in a new `tests/r6/mgl/taxonomy/` folder.

## Design

1. `corpus.py taxonomy [--root DIR] [--sources FILE] [--registry FILE] [--p1 FILE] [--json OUT] [--md OUT] [--check]`
   (contract: contracts/taxonomy-cli.md). Loads the corpus with `load(root, sources)`; a loader refusal is exit 2.
2. Diagnostic fields read (the only fields read; FR-008):
   - `cell` and `call` records: the raw recorded row the loader keeps (`Corpus.raw`): field `error` (string).
   - `stage` records: the stage file parsed as JSON: `reasons` (list of strings), `reason`, `revised.reason`, and the
     lists `errors`, `warnings`, `findings` (strings, or objects with `code`, `line`, `column`). `rulesRun` and
     `rulesSkipped` are rule names, not diagnostics, and are never read. A stage file that is not JSON (MGL text) or is
     missing is unreadable.
   - `session` records: no diagnostic field exists in the loader schema; counted without diagnostics.
   - P1 refusal rows (`docs/lab/p1/RESULTS.md`, the named extra source): table rows under a `## <Provider> (<model>, ...)`
     heading; each run row is one record; a row whose plan cell starts with `**refused**` carries the backticked codes,
     `×N` multiplicity and `(lines a-b)` locator.
3. Diagnostic line parsing (Q4): (a) lint form `^<code> \| <line>:<col> \|`; (b) compiler form `<line>:<col>: (error|warning|note) <code>:`
   anywhere in the string (the first match; a wrapper prefix such as `bench.real.invalid_plan:` is not a code);
   (c) structured objects use their `code`, `line`, `column`. `<code>` is `[a-z][a-z0-9_]*(\.[a-z0-9_]+)+`. Bracketed
   tags (`[gen.bad_range]`) are message text, never a code. A string with an error but no parsable code adds 1 to the
   record's `uncoded_error_strings` count (the record stays "without diagnostics"); its text is not stored.
4. Turn kind and next-turn disposition (FR-004/FR-005):
   - stage file `<S>.turn<N>.refused` = first turn when N = 1, repair turn otherwise; its next turn is `<S>.turn<N+1>.refused`
     if present, else the accepted `<S>.json` if present (removed when the next turn lacks the code, kept otherwise).
   - stage `revised.reason` = repair turn (a revision of an accepted plan), no next turn.
   - other stage reasons = first turn, no next turn.
   - cell or call `error`: repair turn when the row records `repairs` >= 1, else first turn; it is the final error, no next turn.
   - P1 refused row after "N repair turn(s)" with N >= 1 = repair turn, no next turn; otherwise first turn.
   Removal rate = removed / (removed + kept), reported with n; `null` when n = 0.
5. Registry join: code found = stage, rule (production), severity; family = code up to its last dot. Not found = row in
   `unregistered` with counts only.
6. Redaction guard: every string read in step 2 is checked against `CANARIES` = (`MG739-CANARY-UNREDACTED`,
   `sk-ant-`); a hit raises a refusal naming record id and field (exit 2, nothing written, canary not echoed).
   Outputs carry codes, locators, counts, provider, model labels, record ids, source ids, paths and sha256 only.
7. Determinism: rows sorted by code, providers sorted, `json.dumps(sort_keys=True, indent=1)`, LF endings, no clock.
   `--check` compares the regenerated JSON and Markdown with the given files (exit 1 on difference).
8. Report: Markdown with a header (basis: recorded data only, 0 USD, observational, feeds fix ranking only), record
   counts by class, source and grade, the per-code table (code, stage, production, family, first and repair counts per
   provider, removed/kept/no next turn, removal rate with n), the family table, the unregistered block, and the input
   hashes (per-source `files_sha256` from the census, registry sha256, P1 file sha256).

## Traceability

| Scenario | Test | Evidence |
|---|---|---|
| US1 1-6 (counts, removal, registry join, unregistered, determinism, loader refusal) | governance.r6_mgl_mine_diagnostics | .autonomy/evidence/MG-739/<run>/test-mine.log |
| US2 1-3 (canary refusal, no free text, committed report scan) | governance.r6_mgl_mine_diagnostics_redaction | .autonomy/evidence/MG-739/<run>/test-redaction.log |
| Real-data report | quickstart step 2 (`--check` equal) | .autonomy/evidence/MG-739/<run>/taxonomy-check.log |

Each evidence entry records command, exit code, log sha256 and revision.

## Assumptions

- Recorded evidence is local only (owner 2026-12-05). The real-data report is generated with `--root` pointing at a
  local copy of the listed sources whose loader census `sources` block equals the committed corpus census; the report
  records each source's `files_sha256` so anyone holding the evidence can regenerate and `--check` it. The tests never
  need the real evidence.
- The P1 refusal rows are committed text named by the scope; they are read as one extra named source (reversible).
- Canary strings: a fixed marker that no recorded record contains plus the Anthropic key prefix `sk-ant-`.
- Locator for P1 rows is `lines a-b` as written; for cell errors the `line:col` of the compiler form.
- Tests use exit codes only (no PASS_REGULAR_EXPRESSION), so no test-honesty entry is needed.

## Known issues

- Analyze (round 1, LOW): the 30 s performance goal has no dedicated test (the real-data run is timed in the evidence log); FR-007 leaves the real-data JSON path to this plan (`docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json`).

- Cells store only the final error of an attempt; earlier-turn diagnostics of MG-286 cells are not recorded, so their
  first-turn counts are a lower bound (stated in the report).
