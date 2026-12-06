# Feature Specification: Retire ledger.py, feature_evidence.py and their Python harnesses

**Feature Branch**: `feat/mg-870-retire-ledger-python`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-870 (Round 6 amendment cpptools2, engineering-only, no research id). Retire
scripts/ledger.py and scripts/feature_evidence.py and their Python harnesses; add mg_ledger current, real and summary;
the differential tests become fixed expected-output tests on a pinned ledger; the seven CTest names of the deleted
harnesses stay and run mg_ledger cases; every caller moves to mg_ledger; the guard drops the files from its pending
list. Part B follows as MG-873. Failure that must be detectable: a test, CMake file or guarded doc still runs or names
a deleted script, or an mg_ledger command changes its output unnoticed."

## Context

MG-838..MG-842 ported `scripts/ledger.py` and `scripts/feature_evidence.py` to the C++ program `mg_ledger`, and the
ports were kept honest by differential tests that ran both tools on the same inputs. MG-869 (the close of the C++
tooling amendment) left these scripts and the Python harnesses that run them as temporary guard entries "pending
MG-869b". This feature removes them.

**Divergence 1 (owner request 2026-12-05, "do MG-869b now")**: the follow-up MG-869b of MG-869 gets the MG id MG-870
in a new engineering amendment `cpptools2` of Round 6.

**Divergence 2 (lead split under cycle-time rule 7, reversible lead decision 2026-12-05)**: the full MG-869b was
estimated above 3 hours and is split:

- **MG-870 (this feature, part A)**: delete `scripts/ledger.py`, `scripts/feature_evidence.py`,
  `tests/ledger_cpp/fixed_now.py`, `tests/ledger_cpp/writer_form.py` and the seven harnesses
  `tests/scripts/test_ledger.py`, `test_ledger_wording.py`, `test_ledger_extend.py`, `test_ledger_extend_round5.py`,
  `test_ledger_extend_round6.py`, `test_round2_audit.py` and `test_round6_amend_sequence.py`; add the mg_ledger
  commands `current`, `real` and `summary`; a C++-only expected-output harness; the gate and command-hint switch; the
  guard list update.
- **MG-873 (follow-up, part B)**: delete `scripts/round6_bootstrap.py`, `scripts/speckit_feature.py`,
  `scripts/premerge_check.py` and `scripts/baseline_check.py` with their differential sides, and leave the guard in
  its final state (no "pending MG-869b" entry). The lead appends MG-873 in the daily amendment window together with
  MG-871/872 (reserved for the multi-key amendment); this feature does not create a ledger record for it.

**Divergence 3 (reversible lead decision 2026-12-05)**: `cpptools2` is an engineering amendment. It has no research
(R6) id, so its plan entry is written by hand in the active plan `docs/lab/engineering/autocreator.md` only;
`docs/lab/engineering/rounds/round6/round6-plan.md` stays an exact render of the research proposal. The id map header
of the amendment says `"research": "none"`, `mg_ledger amend-round6` appends the record from the active plan, and
`governance.round6_migration` counts the id as a ledger record but not as a `round6-plan.md` entry or an id-map
feature.

**Deleted files** of this feature are the eleven files listed for MG-870 above. **Part B scripts** are the four files
listed for MG-873. The **guarded docs** are those of `governance.r6_no_python_tooling` (`CLAUDE.md`, `CONTRIBUTING.md`,
`README.md` and the Markdown files under `docs/guides/`, `docs/process/` and `docs/architecture/`).

A **fixture** is a tracked text file under `tests/ledger_cpp/expected/<set>/<case>.txt` that holds, for one case, the
exit code of mg_ledger, whether the ledger changed (with the number and sha256 of the changed lines), the sha256 of
every other file the case compares, and the normalized standard output. The **pinned ledger** is
`.autonomy/ledger.json` at a fixed main commit, read with `git show`, so later ledger records do not change a fixture.
**Normalized output** replaces the scratch directory, the case directory, the repository path and the HEAD commit id
with placeholders and drops the line `info: local evidence not available ...` (local evidence is gitignored since the
2026-12-05 history rewrite, so the line depends on the machine).

The **parity record** is `specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md`: the differential run
(both tools on the same cases) on the pinned commit, all equal, that the fixtures were recorded after.

## Clarifications

### Session 2026-12-05

- Q: Is the experiment pipeline under `scripts/experiments/` affected? → A: No. It stays Python under the owner's
  experiments exception; this feature touches no file there.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.
- Q: What happens to `scripts/round6_bootstrap.py`, which imports and runs `scripts/ledger.py` in two subcommands
  (`dry-run`, `amend-dry-run`)? → A: Until MG-873 deletes it, those two subcommands stop with exit 2 and a message
  naming their successors (`mg_ledger round bootstrap dry-run` and `mg_ledger round amend dry-run`); its other
  subcommands are unchanged. `governance.round6_bootstrap` runs mg_ledger only.
- Q: May a `_diff` CTest name stay although it no longer compares two tools? → A: Yes. Every existing name stays (it
  now compares mg_ledger with fixtures); the only name change is the new `governance.r6_mg_ledger_commands`.
- Q: Are texts written into ledger records and provenance manifests (for example the warning text of
  `ledger-amend-*.json` that names `ledger.py amend-round6`) switched to mg_ledger? → A: No. Those are historical
  bytes checked by sha256; only hints printed to the terminal and the docs switch.
- Q: How long may a converted test run? → A: Each converted test keeps a CTest TIMEOUT of at most 600 s and must
  finish well inside it on an idle machine; the converted tests together must not take longer than the Python
  harnesses they replace (times from the base run and the merged run are written to the parity record).
- Q: When a case's fixture differs because mg_ledger was changed on purpose, how is the fixture updated? → A: Only by
  re-running the harness with `RECORD=ON` in the change that alters the behaviour, with the reason in that commit;
  the parity record keeps the original differential run, and a re-recorded case is listed there with its reason.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The lead keeps the ledger with mg_ledger alone (Priority: P1)

The lead records a gated feature, sets states, validates the ledger, writes the evidence page and the owner review,
reads the current feature, records a real-validation sub-gate and prints a summary, with mg_ledger only. No Python
ledger tool exists any more.

**Why this priority**: the ledger is the execution record; the lead cannot work without these commands.

**Independent Test**: `governance.r6_mg_ledger_commands` plus the record, set and validate fixture tests on the
pinned ledger.

**Acceptance Scenarios**:

1. **Given** the repository ledger, **When** the lead runs `mg_ledger current MG-870`, **Then** it sets `current` to
   MG-870 and exits 0 (printing nothing, as ledger.py did); **Given** an unknown id, **Then** it exits 1 with nothing
   on stdout and the reason on stderr, and the ledger is unchanged.
2. **Given** a feature with a `real_validation` entry, **When** the lead runs `mg_ledger real MG-063 pass --evidence
   PATH --kind real-audio-device`, **Then** the entry is set, an earlier evidence entry with the same path is replaced
   (not duplicated), and the ledger still validates.
3. **Given** a real-validation pass whose evidence kind is a mock, **When** the lead runs `mg_ledger real`, **Then**
   the command exits with the same code and message as `ledger.py real` did on the pinned commit (recorded fixture),
   and `mg_ledger validate` reports the mock pass.
4. **Given** the repository ledger, **When** the lead runs `mg_ledger summary`, **Then** it prints the current feature,
   the planned-but-not-appended range if any, the state counts and the real-validation counts, equal to the output of
   `ledger.py summary` on the pinned commit.
5. **Given** a gated feature, **When** the lead runs `mg_ledger record ID MANIFEST --tests REGEX --replace`, `mg_ledger
   set ID pass`, `mg_ledger validate`, `mg_ledger evidence` and `mg_ledger owner-review --write`, **Then** each exits 0
   and the pages are written, with no Python started.

---

### User Story 2 - The converted tests catch an mg_ledger output change (Priority: P1)

A change to mg_ledger alters an exit code, a printed line or a written ledger. The fixture tests that replaced the
differential tests fail and show which case changed.

**Why this priority**: without the Python twin, the fixtures are the only guard against a silent behaviour change.

**Independent Test**: the harness's planted perturbation case and a fixture compare on the pinned ledger.

**Acceptance Scenarios**:

1. **Given** the fixtures and the pinned ledger, **When** `governance.r6_ledger_cpp_validate_diff` (and the record,
   set and lint tests) run, **Then** every case equals its fixture and the test passes.
2. **Given** a case whose mg_ledger output differs from its fixture in one line (the planted perturbation), **When**
   the harness runs, **Then** it exits non-zero and prints the case name with the expected and actual fingerprint.
3. **Given** a case without a fixture, **When** the harness runs without `RECORD=ON`, **Then** it fails naming the
   missing fixture; it never creates fixtures by itself.
4. **Given** a later ledger record on main, **When** the tests run, **Then** no fixture changes, because cases read the
   pinned ledger.

---

### User Story 3 - The seven legacy test names keep running (Priority: P1)

`governance.ledger_validator`, `governance.ledger_wording`, `governance.round2_audit`,
`governance.ledger_extend_negative`, `governance.ledger_extend_round5_negative`, `governance.ledger_extend_round6` and
`governance.round6_amend_sequence` still exist and pass, now running mg_ledger cases instead of Python harnesses.

**Why this priority**: the gate manifests and the ledger records name these tests; a missing name would read as a lost
check.

**Independent Test**: `ctest -N` list diff against the base commit, and the seven tests.

**Acceptance Scenarios**:

1. **Given** the merged tree, **When** `ctest --preset windows-msvc-release -N` runs, **Then** it lists every name of
   the base commit plus `governance.r6_mg_ledger_commands`, none removed (the diff is recorded in the parity record).
2. **Given** each of the seven names, **When** it runs, **Then** it runs a named subset of the case sets on mg_ledger
   and passes; the parity record maps each deleted harness test to the case that covers it, or to the reason it is not
   carried over (a test of Python internals with no command-line behaviour).

---

### User Story 4 - Nothing runs or names the deleted scripts (Priority: P2)

A person reading the guides or the gate output, or an agent following a command hint printed by mg_ledger or
mg_repo_check, is sent to an mg_ledger command, never to a deleted script.

**Why this priority**: a hint that names a deleted script sends the reader to a command that no longer exists.

**Independent Test**: `governance.r6_no_python_tooling` and its self-test; a scan of CMake and test files.

**Acceptance Scenarios**:

1. **Given** the merged tree, **When** the guard runs, **Then** it passes, prints no `PENDING MG-869b` line for any
   deleted file (the four part B scripts may still be pending), and no guarded doc names `ledger.py` or
   `feature_evidence.py`.
2. **Given** a planted guarded doc line naming `scripts/ledger.py` or `feature_evidence.py`, **When** the guard runs,
   **Then** it exits 1 with `[deleted-script-in-docs]`.
3. **Given** the gate (`cmake -P cmake/gate.cmake`), **When** its ledger step runs and it prints its record hint,
   **Then** both name `mg_ledger`, not a Python script.
4. **Given** the hints that mg_ledger and mg_repo_check print after `amend-round6`, `extend`, `evidence` and validate
   errors, **When** they are printed, **Then** they name mg_ledger commands.

### Edge Cases

- A Part B script that still imports `ledger.py` (`round6_bootstrap.py`) refuses those subcommands with exit 2 and the
  successor names (see Clarifications), instead of failing with an import error.
- A case that writes no file beyond the ledger records only the ledger change line.
- Output that depends on the machine (local evidence present or not) is dropped before compare.
- A fixture file written with other line endings compares equal (fixtures are compared after newline normalization).
- `governance.ledger_extend_round6` cases about `amend-round6 --check-manifest` whose output grows with every new
  amendment are pinned to the pinned ledger and id map, so a later amendment does not change them.
- The ledger tool's historical texts inside records and provenance manifests keep naming `ledger.py`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The eleven deleted files MUST be removed, and no CTest registration, CMake file under `cmake/` or
  `tests/`, or guarded doc MUST run or name `scripts/ledger.py`, `scripts/feature_evidence.py`, `fixed_now.py` or
  `writer_form.py` (comments recording which retired Python function or test a C++ function or a test case reproduces are
  allowed; they name provenance, not a command to run).
- **FR-002**: mg_ledger MUST provide `current ID`, `real ID STATE [--note TEXT] [--evidence PATH] [--kind KIND]` and
  `summary` with the exit codes, printed lines and ledger writes of the `ledger.py` commands of the same names on the
  pinned commit. `init` and `amend-round4` are not ported (both only refuse on the current ledger).
- **FR-003**: The C++-only harness `tests/ledger_cpp/ledger_cases.cmake` MUST run mg_ledger on each case of the named
  case sets against the pinned ledger in a scratch directory, compare the fingerprint (exit code, ledger change, sha256
  of compared files, normalized standard output) with the case's fixture, fail naming each differing case, and write
  fixtures only with `RECORD=ON`. It MUST start no Python.
- **FR-004**: The fixtures MUST be recorded on the pinned main commit after a differential run in which `ledger.py`
  and mg_ledger gave equal fingerprints on every carried-over case; the parity record MUST name that commit, the
  number of cases per set, the differences found and how each was resolved, and the cases added for the new commands.
- **FR-005**: The differential tests `governance.r6_ledger_cpp_validate_diff`, `_record_diff`, `_set_diff`,
  `_lint_diff`, `_negative`, `_roundtrip` and `_evidence_diff` MUST keep their names and run without Python
  (fixtures, or mg_ledger-only checks for the round trip and negatives). `governance.round6_bootstrap` and
  `governance.r6_ledger_lint` MUST run without `ledger.py`.
- **FR-006**: The seven legacy test names (User Story 3) MUST be registered and run case subsets on mg_ledger; the
  parity record MUST map every test method of the seven deleted harnesses to a covering case or a stated reason.
- **FR-007**: A new test `governance.r6_mg_ledger_commands` MUST run the `current`, `real` and `summary` cases.
- **FR-008**: `cmake/gate.cmake` MUST run `mg_ledger validate` for its ledger step and print an `mg_ledger record ...`
  hint; the hints printed by mg_ledger and mg_repo_check MUST name mg_ledger commands; texts written into ledger records
  and provenance manifests MUST stay byte-identical.
- **FR-009**: `governance.r6_no_python_tooling` MUST drop the eleven deleted files from its pending list, add
  `ledger.py` and `feature_evidence.py` to its deleted-script docs rule, keep the four part B scripts pending (successor
  shown as MG-873), and its self-test MUST pass with planted cases for the new names. `scripts/README.md` MUST name what
  is left in `scripts/`.
- **FR-010**: `scripts/round6_bootstrap.py` `dry-run` and `amend-dry-run` MUST exit 2 with a message naming their
  mg_ledger successors; no other part B script changes behaviour.
- **FR-011**: All new code MUST follow the portable rule: standard C++20 plus CMake and CTest; no `windows.h`, COM,
  .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; Qt-free; offline with zero outbound
  connections; no download; 0 USD.
- **FR-012**: Local evidence of the feature (`.autonomy/evidence/MG-870/`, gitignored) MUST hold the differential run
  log and reports; the tracked parity record MUST name each log's sha256. Evidence carries no credentials and no user
  home paths.
- **FR-013**: Each converted test MUST have a CTest TIMEOUT of at most 600 s; the parity record MUST list the
  run time of the deleted harnesses on the base commit and of the converted tests on the merged tree.
- **FR-014**: A fixture MUST change only through `RECORD=ON` in a commit that states the reason; the parity record
  lists each re-recorded case with its reason.


### Key Entities

- **Case**: a CMake file under `tests/ledger_cpp/cases/<set>/` that prepares inputs from the pinned ledger and names
  the mg_ledger arguments, expected text, compared files and dropped lines.
- **Fixture**: the recorded fingerprint of one case (see Context).
- **Parity record**: the tracked summary of the differential run the fixtures were recorded after.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the eleven deleted files exist, and a scan of CMake files, CTest registrations and guarded docs
  finds 0 runs or names of them.
- **SC-002**: 100% of the carried-over cases gave equal results for both tools in the recorded differential run, and
  100% of them equal their fixtures on the merged tree.
- **SC-003**: The `ctest -N` list of the merged tree has 0 removed names and exactly 1 added name
  (`governance.r6_mg_ledger_commands`).
- **SC-004**: The tests named in the plan acceptance pass (`governance.r6_no_python_tooling`,
  `governance.r6_no_python_tooling_selftest`, `governance.ledger_validator`, `governance.ledger_wording`,
  `governance.round2_audit`, every `governance.r6_ledger_cpp_*`, `governance.r6_mg_ledger_commands`), and the full
  Release suite passes after the final merge of main (apart from failures present on main itself, named in the
  report).
- **SC-005**: The lead's ledger cycle (record, set, validate, evidence, owner review, current, real, summary) completes
  with 0 Python processes started.
- **SC-006**: The converted tests together take no longer than the deleted Python harnesses took on the base
  commit (both times in the parity record).

## Assumptions

- Lead decision (reversible): the engineering amendment form (Divergence 3) is the smallest change that keeps
  `round6-plan.md` a render of the research proposal and needs no research id.
- Lead decision (reversible): the pinned commit is a main commit taken right before the fixtures are recorded; moving
  the pin later means re-recording every fixture after a new differential run, which needs the deleted script from git
  history (`git show <rev>:scripts/ledger.py`), so the pin moves only when a case must change.
- Lead decision (reversible): `governance.round6_amend_sequence`, whose Python cases all skipped on the current ledger,
  runs the amendment cases of the `extend` set (61..67) instead; this makes it a real check again.
- The 2026-12-05 history rewrite made `.autonomy/evidence/` local; failures of `governance.round6_migration` caused by
  that rewrite are fixed on main by a separate change (slot-5) and are not part of this feature.
- Dependencies: MG-869 (guard), MG-651/MG-652 (ledger process features), MG-838..MG-842 (the mg_ledger ports).
