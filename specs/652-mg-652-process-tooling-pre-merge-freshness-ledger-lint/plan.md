# Implementation Plan: Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze (MG-652)

**Branch**: `feat/mg-652-process-tooling` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/652-mg-652-process-tooling-pre-merge-freshness-ledger-lint/spec.md`

## Summary

Engineering process tooling from RP-167 (`docs/lab/eng-support/process-friction.md`), proposals P1, P2, P4 and P5
(P3, the source registers, is an engineering chore and out of scope):

- (P1) `scripts/premerge_check.py check` compares the spec.md, plan.md and checklist blob hashes of each recorded (pass)
  feature in scope on a branch with those at its ledger `source_revision`, refuses the merge when a gated spec changed
  (`STALE`), lists checklists that still contain `- [ ]` (`UNTICKED`) and runs in under 10 s (one `git cat-file
  --batch-check` call for all blobs). `agent_slot.ps1 -Release` runs it before a slot is released (and `-Check` runs it
  alone), so it is part of the lead's merge step without a manual call.
- (P2) `ledger.py lint` flags a pass-to-non-pass transition without a new `notes` entry, an attempts increase without a
  new gate run id and a pass feature whose spec directory changed after `source_revision`; `speckit_feature.py` writes
  `started_utc` into `{spec_dir}/started.json` when it binds a feature and `ledger.py set`/`record` copy it into the
  record when that record's `started_utc` is null.
- (P4) tests are registered in per-area `tests/<area>/CMakeLists.txt` files that the top-level tests/CMakeLists.txt only
  includes; generated files (UX inventory, feature evidence, owner review, golden fixtures) are regenerated after a merge
  and never resolved by hand (`scripts/generated_files.py list|check`); `premerge_check.py order` prints a batch merge
  order with golden-touching branches last.
- (P5) a gated spec stays byte-identical; later amendments go into `specs/<feature>/amendments/NNN.md`, referenced in the
  ledger notes (`premerge_check.py frozen`, also used by `ledger.py lint`).
- The rules are written in `docs/lab/engineering/rounds/round6/process-rules.md`.

Scheduled in the same early batch as the stable-goldens feature; every later build feature that edits tests/ registers
its tests in a per-area list. Scripts (stdlib, `python -I`), the slot script and the CMake test-list split; no product
source change, so mg_core stays Qt-free; the core-release build (gate, B6) proves it and the test-name list proves the
split lost nothing.

## Technical Context

**Language/Version**: Python 3.10+ standard library (`python -I`), Windows PowerShell 5.1 (slot script), CMake 3.2x test lists

**Primary Dependencies**: git (plumbing: `cat-file --batch-check`, `merge-base`, `diff --name-only`, `ls-tree`, `show`)

**Storage**: files only (`.autonomy/ledger.json` read-only, `{spec_dir}/started.json`, `tests/r6/process/test-names-before-split.txt`)

**Testing**: CTest governance tests running unittest modules from `tests/r6/process/` against private temporary git repositories and read-only replays of this repository's history

**Target Platform**: Windows x64 developer machines and the `windows-ci` runner (fetch-depth 0, so the historical replay commits exist)

**Project Type**: repository process tooling (scripts, tests, docs)

**Performance Goals**: `premerge_check.py check` under 10 s on this repository (prototype of the blob comparison over all 641 pass features: 1.5 s)

**Constraints**: offline, zero outbound connections, no credentials, never writes `.autonomy/ledger.json` from an agent, no src/ change

**Scale/Scope**: about 650 ledger records, about 2400 spec/plan/checklist blobs, about 2400 registered test names

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native Windows toolchain: PowerShell 5.1, CMake presets, Python run with `python -I`; no WSL or MinGW. PASS.
- II Offline, deterministic core: no network; no src/ change; mg_core stays Qt-free (the gate's core-release build proves it). PASS.
- III Modular engines and safe integrations: not touched. PASS.
- IV MIDI correctness: not touched. PASS.
- V Test-first, evidence-backed: six named governance tests are written first and fail before the implementation; evidence in `.autonomy/evidence/MG-652/process-tooling.json`. PASS.
- VI Honest quality: the tool reports findings only; no quality claim. PASS.
- VII Provenance, privacy, license: no credentials or personal data in fixtures or evidence; MIT preserved; no attribution. PASS.
- Workflow and gates: the lead keeps writing ledger records; the lint only reads. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/652-mg-652-process-tooling-pre-merge-freshness-ledger-lint/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md       # commands, options, finding codes, exit codes
├── checklists/            # requirements.md, build.md
└── tasks.md
```

### Source Code (repository root)

```text
scripts/premerge_check.py          # new: check | order | frozen
scripts/generated_files.py         # new: list | check
scripts/ledger.py                  # lint command; started_utc copy in set/record
scripts/speckit_feature.py         # writes {spec_dir}/started.json on first bind
scripts/agent_slot.ps1             # -Release runs the check first; -Check
tests/CMakeLists.txt               # includes only (no add_test)
tests/<area>/CMakeLists.txt        # per-area test lists (split, one late commit)
tests/r6/process/                  # unittest modules, planted-repo helpers, test-names-before-split.txt
docs/lab/engineering/rounds/round6/process-rules.md
```

**Structure Decision**: one shared module (`premerge_check.py`) holds the blob comparison, scope and frozen-spec logic;
`ledger.py lint` imports it (path inserted explicitly because `python -I` does not add the script directory).

## Design

### premerge_check.py

- `check [--repo DIR] [--branch REF=HEAD] [--base REF=main] [--ledger-ref REF=base] [--feature ID]... [--all] [--from N=644]`.
  Ledger read with `git show <ledger-ref>:.autonomy/ledger.json` (or `--ledger FILE`). Changed paths:
  `git diff --name-only $(git merge-base base branch) branch`. Scope (FR-002): pass features whose `spec_path` prefixes a
  changed path, `--feature` ids, every pass feature with number >= `--from`; `--all` = every pass feature.
  For each in-scope feature: files = spec.md, plan.md and `checklists/*.md` present at the branch (one `git ls-tree -r
  --name-only <branch> -- specs/`) or at the source revision (`ls-tree` per in-scope feature only); blob ids for
  `<rev>:<path>` and `<branch>:<path>` from one `git cat-file --batch-check` call; any difference is `STALE <id> <path>`
  unless accepted as wording (below). Checklists: every changed `specs/*/checklists/*.md` and every checklist of a
  `--feature` id at the branch, counted for lines matching `^\s*- \[ \]` → `UNTICKED <path> <n>`.
  Output one line per finding, then `premerge_check: OK|FAIL (<k> features in scope, <s> s)`; `--json` prints a JSON
  object. Exit 0/1/2.
- Wording coexistence: a feature with `wording_note` whose `source_revision` equals its own and whose `blobs` for spec.md
  and plan.md equal the branch blobs is not `STALE` for those two files (the concurrent chore's `ledger.py wording`).
- `order BRANCH... [--repo DIR] [--base main]`: golden paths = changed paths under `tests/fixtures/`, or whose file name
  contains `golden` or `.expected.`; prints `<n> <branch>` lines, non-golden first in input order, golden after in input
  order with ` golden: <paths>`; generated files touched are named with ` regenerate: <paths>` (from generated_files.py).
- `frozen [--repo DIR] [--rev REF=HEAD] [--ledger FILE|--ledger-ref REF] [--from N=644] [--all]`: for each pass feature in
  range, `git diff --name-status <source_revision> <rev> -- <spec_path>`; every entry is `FROZEN-DRIFT <id> <path>` except
  `amendments/NNN.md` (3 digits) whose relative path appears in one of the feature's `notes` (else
  `AMENDMENT-UNREFERENCED`), and spec.md/plan.md accepted by a valid wording note. Pass without revision: `NO-REVISION`.

### ledger.py lint

- `lint [--before FILE | --base REV=HEAD] [--from N=644] [--no-frozen]`; current = `MG_LEDGER_PATH` or the repo ledger.
  For each feature id in both: `REOPEN-NO-REASON` when before.state == pass, after.state != pass and after.notes has no
  entry absent from before.notes (the chore's `--reopen-owner` note qualifies); `ATTEMPT-NO-GATE` when after.attempts >
  before.attempts and after.checks hold no `run_id` absent from before.checks; `NO-START` for number >= from, state not
  pending, `started_utc` null and no `{spec_path}/started.json`; frozen findings from `premerge_check.frozen_findings`
  on HEAD for number >= from (skipped with `--no-frozen` or without git). Exit 0/1/2.
- `set`/`record`: when the record's `started_utc` is null and `{spec_path}/started.json` holds one, copy it.

### speckit_feature.py

- After binding, `write_started(spec_dir, fid)` writes `{"id": fid, "started_utc": now}` to `started.json` only if absent
  (first bind wins); if the ledger record already has `started_utc`, that value is written instead.

### agent_slot.ps1

- `-Release`: before detaching, derive the feature id from the branch name (`feat/mg-NNN-...` → `MG-NNN`), run
  `python -I scripts/premerge_check.py check --branch HEAD --base <Base> [--feature MG-NNN]` in the slot; non-zero →
  throw (slot stays on its branch). `-Check`: run the same and exit with its code, no release. `-SkipCheck` is not
  offered.

### generated_files.py

- Registry: UX inventory Markdown (check: `render_md(inventory.json) == inventory.md`, regenerate: `python -I
  scripts/ux_inventory.py generate --tool <mg_studio_tests> --program ux_inventory`), UX inventory JSON (needs the Qt
  tool; ctest `ux.inventory_drift`), feature evidence (`python -I scripts/feature_evidence.py [--check]`), owner review
  (`python -I scripts/ledger.py owner-review --write|--check`), golden fixtures (`tests/fixtures/**`: re-pinned by the
  owning suite's update step, never by hand). `list` prints them; `check [--root DIR] [--all]` runs the Qt-free checks
  (UX Markdown by default; `--all` adds the two ledger-derived checks) and prints `GENERATED-DRIFT <path>`.

### Per-area test lists (late single commit)

- Right after a final `git merge main`: record `ctest --preset windows-msvc-release -N` names (sorted) to
  `tests/r6/process/test-names-before-split.txt`, cut the top-level tests/CMakeLists.txt into consecutive blocks in the
  same order and move each into `tests/<area>/CMakeLists.txt`, included with `include()` (not `add_subdirectory`, so
  `CMAKE_CURRENT_SOURCE_DIR`, `CMAKE_CURRENT_BINARY_DIR`, the directory `TESTS` property and variable scope stay those of
  tests/). Areas follow the existing block topics (for example unit, cli, mcp, qt, governance, mgl, regression, perf).
  Existing `tests/*.cmake` includes stay. Re-configure and compare the names: identical, then commit.
- `governance.r6_test_lists_per_area` checks: no `add_test(` in the top-level file; every `tests/*/CMakeLists.txt` is
  included by it and every included file exists; with `--build-dir` and `--config Release` given (Qt build), every name
  in the snapshot is still listed by `ctest -N --show-only=json-v1` (names are only ever added; a deliberate removal
  updates the snapshot in the same commit).

### Tests (tests/r6/process/, registered in tests/governance/CMakeLists.txt)

| Test | Module | Covers |
|---|---|---|
| governance.r6_premerge_freshness | test_premerge_freshness.py | US1 1-4 (historical replay `d119dc5bfe^` vs `8c9fb5a5^`, planted unticked and clean branches in a temp repo, under 10 s, `agent_slot.ps1 -Check` refusal on a planted slot) |
| governance.r6_ledger_lint | test_ledger_lint.py | US2 1-5 (planted ledger pairs, start record, set copies started_utc) |
| governance.r6_test_lists_per_area | test_test_lists_per_area.py | US4 1-2 (repo files, planted copies, snapshot vs ctest -N) |
| governance.r6_generated_files_regenerated | test_generated_files.py | US4 3 (hand-edited and regenerated UX inventory copies) |
| governance.r6_merge_order | test_merge_order.py | US4 4 (planted branches in a temp repo) |
| governance.r6_spec_frozen_at_gate | test_spec_frozen.py | US3 1-4 (planted repo; repo frozen check for MG-644+) |

Every module also asserts the negative case of its spec failure line.

## Data and fixtures

- Historical replays from process-friction.md: `d119dc5bfe^` (MG-202 spec edited after its gate by `8c9fb5a5`), and the
  merge commits `a340866519` (re-gate after checklist fixes), `127f75a2c7` (tests/CMakeLists.txt conflict) and
  `f15a9bb396` (UX inventory conflict), used in the evidence file as illustrations (the order and generated-file rules
  would have routed them); only `d119dc5bfe^` is a pass/fail test input.
- Planted branches, ledgers and specs are built at test time in private temporary git repositories by
  `tests/r6/process/planted.py` (no committed binary fixtures).

## Evidence

`.autonomy/evidence/MG-652/process-tooling.json`: command, exit code, log sha256 and revision for the count check, the six
named tests, the full Release ctest, the replay timing and the before/after test-name comparison.

## Assumptions

- Round 6 starts at MG-644: the frozen and NO-START rules default to MG-644 and later (`--from`); Round 1-5 historical
  drift (139 features whose spec directories were created after their gate) is informational (`--all`).
- The start record lives in the spec directory because agents never write the ledger; the lead's next `set` or
  `record` copies it.
- `include()` of `tests/<area>/CMakeLists.txt` is chosen over `add_subdirectory` to keep test working directories and
  directory properties unchanged.
- The concurrent chore's no-reopen guard and wording notes land on main first or later; the lint and the checks read
  their record fields (`notes`, `wording_note`) if present and work without them.
- Exit codes follow the repository script convention 0/1/2; no studio CLI code is added.

## Known issues

- A reopen followed by a re-pass between two compared ledgers is invisible to the transition lint (same limitation as
  RP-167); the lead runs the lint after each ledger write.
- Analyze LOW I1: the constitution names a Debug build; slots skip Debug and core builds by owner decision B6 (the lead's
  gate compiles Debug and builds/tests the core).

## Complexity Tracking

No constitution violations.
