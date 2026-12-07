# Round 6 process rules (MG-652, R6-250)

Status 2026-12-07: the Python tools named below were ported to C++ by the tooling amendment (MG-836..869) and the
scripts are gone. Read `python -I scripts/ledger.py lint` as `mg_ledger lint`, `scripts/speckit_feature.py MG-NNN` as
`mg_ledger bind MG-NNN`, `scripts/feature_evidence.py` as `mg_ledger evidence`, `scripts/ledger.py owner-review
--write` as `mg_ledger owner-review --write`, and `scripts/premerge_check.py order|frozen` as `mg_ledger premerge
order|frozen`. The rules themselves are unchanged.

Source: research proposal RP-167 (`docs/lab/eng-support/process-friction.md`), proposals P1, P2, P4 and P5. P3 (the
source registers) is an engineering chore outside MG-652. All tools are standard-library Python run with `python -I`,
offline, and never write the ledger; exit codes are 0 (no finding), 1 (findings, one line each:
`<CODE> <id> <path> (<detail>)`) and 2 (usage, unknown revision, repository or unreadable ledger).

## 1. Pre-merge evidence freshness (P1)

- Before merging a slot branch the lead runs `cmake -DSLOT=N -DACTION=check -P cmake/agent_slot.cmake`, which runs
  `mg_ledger premerge check --branch HEAD --base main --feature MG-NNN` in the slot (the feature id comes from a
  `feat/mg-NNN-...` branch name).
- `STALE <id> <path>`: a recorded (pass) feature's spec.md, plan.md or checklists/*.md differs from the file at its ledger
  `source_revision`. Scope: pass features whose spec directory the branch changes, the `--feature` id and every pass
  feature from MG-644 (Round 6) on; `--all` checks every pass feature (Round 1-5 history includes spec directories created
  after their gate, so `--all` is informational). A spec.md/plan.md edit accepted by `mg_ledger wording` (the wording
  note pins the current blob hashes) is not stale, and neither is a file whose only change is a path substitution
  recorded with `mg_ledger repath` (chore C39; rules in docs/lab/engineering/process/regression-and-ci.md section 6).
- `UNTICKED <id> <path> (n open item(s))`: a checklist the branch changes, or any checklist of the slot's feature, still
  holds `- [ ]`. Fix the spec or plan and tick the item before the merge, never after the gate.
- `cmake -DSLOT=N -DACTION=release -P cmake/agent_slot.cmake` runs the same check first and refuses to release the slot
  (it stays on its branch) when the check fails, so the check is part of every merge even without `ACTION=check`.
- The check takes well under 10 s (one `git cat-file --batch-check` for all blobs). Example replay:
  `mg_ledger premerge check --branch f1176d624e^ --base 2ca3a4c8^` reports `STALE MG-202 .../spec.md`.

## 2. Ledger lint and start times (P2)

- After each ledger write the lead runs `python -I scripts/ledger.py lint` (compares with `HEAD`'s ledger; `--base REV`
  or `--before FILE` for another reference).
- `REOPEN-NO-REASON`: pass moved to another state without a new `notes` entry. `ledger.py set` already refuses a reopen
  unless `--reopen-owner "<reason>"` is given; that note is the reason the lint accepts.
- `ATTEMPT-NO-GATE`: `attempts` rose without a check carrying a new gate `run_id`.
- `NO-START`: a Round 6 feature that leaves pending between the two compared ledgers with no `started_utc` in its
  record and no start record (records that left pending before this tooling existed are not reported again).
- Frozen-spec findings of section 5 for MG-644 and later (`--no-frozen` skips them).
- Start record: `python -I scripts/speckit_feature.py MG-NNN` writes `{spec_dir}/started.json`
  (`{"id", "started_utc"}`) at the first bind; a later bind keeps it. Agents commit it with the spec; `ledger.py set` and
  `ledger.py record` copy it into the record when the record's `started_utc` is null. Agents never write the ledger.

## 3. Per-area test lists (P4a)

- The top-level `tests/CMakeLists.txt` holds no `add_test` line. Tests are registered in per-area lists
  `tests/<area>/CMakeLists.txt`, included with `include("${CMAKE_CURRENT_SOURCE_DIR}/<area>/CMakeLists.txt")` (not
  `add_subdirectory`: the tests build directory, the default working directory and variable scope stay those of tests/).
  The older `tests/*.cmake` topic files stay as they are.
- A feature adds its tests to the list of its area; a new area gets one new file and one new include line.
- `governance.r6_test_lists_per_area` fails on an `add_test` in the top-level file, a per-area list that is not
  included, an include of a missing file, or a name of `tests/r6/process/test-names-before-split.txt` that the Release
  configuration no longer registers. A deliberate test removal updates that snapshot in the same commit.

## 4. Generated files and merge order (P4b, P4c)

- Generated files are never resolved by hand in a merge conflict: take either side, then regenerate.
  `mg_ledger generated-files list` names each kind with its command:
  UX inventory (`tests/repo_check/r6-268/ux_inventory_driver.cmake` with `-DMODE=generate`), feature evidence (`scripts/feature_evidence.py`), owner review
  (`scripts/ledger.py owner-review --write`) and golden fixtures under `tests/fixtures/` (re-pinned by the owning suite's
  update step). `mg_ledger generated-files check` (`--all` adds the ledger-derived files) reports
  `GENERATED-DRIFT <path>` when a committed file differs from its regeneration.
- Batch merge order: `python -I scripts/premerge_check.py order <branch>...` lists branches that touch no golden file
  first and golden-touching branches (paths under `tests/fixtures/`, or a file name containing `golden` or `.expected.`)
  last, keeping the input order within each group, and names generated files to regenerate after each merge. The lead
  re-pins goldens once after the last golden branch.

## 5. Spec freeze at the gate (P5)

- After a feature's gate its spec directory stays byte-identical. A later change (for example an owner amendment) goes
  into a new file `specs/<feature>/amendments/NNN.md` (three digits, numbered from 001) and the ledger `notes` of the
  feature name that path (for example `amendment specs/<feature>/amendments/001.md: <reason>`). An amendment counts as a
  new attempt only when code changes.
- `python -I scripts/premerge_check.py frozen` (and `ledger.py lint`) reports `FROZEN-DRIFT` for any added, changed or
  removed file after `source_revision` (MG-644 and later by default; `--all` for every pass feature),
  `AMENDMENT-UNREFERENCED` for an amendment the notes do not name and `NO-REVISION` for a pass record without a gated
  revision. A wording note (`ledger.py wording`) accepts a spec.md/plan.md wording change with the same FR-/SC- ids.
- Never revert a recorded spec by hand to hide an edit; write the amendment instead.
