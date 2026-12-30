# Feature Specification: A dry run refuses an output folder that holds a real run (MG-5356)

**Feature Branch**: `feat/mg-5356-dry-run-refuses-real-out`
**Created**: 2026-12-30
**Status**: Draft
**Input**: Ledger MG-5356: "a dry run may write into an --out folder that already holds a real run". AC-1: "a dry run into a folder holding a real
run is refused and the folder is unchanged".

Context: a dry run shows what a run would do and cost. It sends nothing, but some commands write their plan into the output folder. What each
command does today when that folder already holds a real run:

| Command | Today |
|---|---|
| `real_validation` dry run with a share | refused (MG-5229) |
| `real_validation` dry run without a share, or with practice answers (`--mock yes`) | writes its plan beside the run; production **replaces** the run's `preflight.json` |
| `mg_evidence run` that isn't registered (`--dry-run`, `--mock`, development binaries) | **deletes** the run's `result.json`, `manifest.json`, `attempts.jsonl`, `result.md` and `deviations.md`, then writes its own |
| `real_validation` dry run with `--backend cli` and an API-key variable set | adds `cli-preflight-refused.json` to the run's folder |
| `real_validation` dry run with a key check beside it (`--dry-run yes --preflight yes`) | the key check **replaces** the run's `result.json` with its own |
| `mg_evidence run` that isn't registered, with `--evidence-dir` | copies its five files over those of a registered run in that second folder and writes `runner-run.json` there |
| `mg_evidence run-all --dry-run`, `ne6 run --dry-run`, `studio ... --dry-run` | only print |
| `mg_evidence kit run` | refuses a folder that isn't empty |
| `factory run --dry-run`, `factory interleave --dry-run` | write nothing into a planned run folder; another plan is refused |

## Clarifications

### Session 2026-12-30

Answered with reversible defaults; no question went to the owner.

- Q: May a dry run with practice answers use the folder of a practice run? → A: Yes, when every record in it is marked as practice; nothing real is lost.
- Q: May a dry run without practice answers use the folder of a practice run? → A: No; MG-5229 already refuses that with a share, and one rule is easier.
- Q: What does a record without a mark count as? → A: A real run. An old production plan without a mark is refused too; the person names another folder.
- Q: Does the refusal come before the check of the authorization record? → A: Yes; a refused authorization writes a file into the folder.
- Q: Is a dry run with a key check beside it a dry run? (lead ruling 562) → A: Yes, for its folder. The key check writes `result.json`, so this pair needs a
  folder without any record, also without one of practice or of an earlier key check.
- Q: Does the rule cover the second folder of `mg_evidence run`, `--evidence-dir`? (lead ruling 562) → A: Yes, the same rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The record of a registered experiment run survives a dry run (Priority: P1)

An operator checks an entry with a dry run and names the folder of the registered run by mistake. The command refuses, and every file is as it was.

**Why this priority**: a registered result is the evidence, and today it is deleted without a question.

**Independent Test**: a made-up folder with a registered result; run the dry run; compare every byte.

**Acceptance Scenarios**:

1. **Given** a folder with the result, the manifest or the running state of a registered run, **When** a run that isn't registered names it,
   **Then** it is refused, the refusal names the file, and no file in the folder changes.
2. **Given** a folder with the result of an earlier dry run, **When** the dry run is repeated there, **Then** it runs as before.
3. **Given** a folder whose result can't be read, or doesn't say what kind of run made it, **When** a dry run names it, **Then** it is refused.
4. **Given** a folder with the copied files of a registered run, **When** a run that isn't registered names it with `--evidence-dir`, **Then** it is refused, that
   folder is unchanged and the output folder isn't made.

### User Story 2 - The record of a paid or local model run survives every dry run (Priority: P1)

**Independent Test**: made-up folders with a record of a real run; a dry run without a share and one with practice answers.

**Acceptance Scenarios**:

1. **Given** a folder with a record of a real run, **When** a dry run without a share names it, **Then** it is refused and the folder is unchanged.
2. **Given** the same folder, **When** a dry run with practice answers names it, **Then** the same holds.
3. **Given** a folder with only practice records, **When** a dry run with practice answers names it, **Then** it runs as before.
4. **Given** a folder with only the plan of an earlier dry run, **When** a dry run names it again, **Then** it runs as before.
5. **Given** a folder with a record of a real run and an API-key variable that is set, **When** a dry run with the Claude Code backend names it, **Then** it is
   refused for the folder and no file is added.
6. **Given** a folder with any record, also one of practice, **When** a dry run with a key check beside it names it, **Then** it is refused and
   `result.json` is unchanged.

### Edge Cases

- The real run was stopped before it wrote a result: its request log or its running state shows it.
- A folder holds practice records and a real one: it counts as a real run.
- A request log without any other record doesn't say whether it is practice: it counts as a real run.
- The authorization record or the Claude Code backend is refused too: the folder is checked first, so no refusal file is written there.
- A run with the Claude Code backend was stopped and left only its request and usage rows: they show it.
- The folder doesn't exist or is empty: as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence run` without a registered run (dry run, practice or development binaries) MUST refuse an output folder that holds a
  result, a manifest or a running state of a registered run, or one of these that can't be read or doesn't name its kind. The same MUST hold for the folder that `--evidence-dir` names.
- **FR-002**: Every `real_validation` dry run MUST refuse an output folder that holds a record of a real run. A dry run with practice answers MAY use
  a folder whose records are all marked as practice.
- **FR-002a**: A `real_validation` dry run without practice answers MUST refuse the folder of a practice run as well.
- **FR-002b**: A `real_validation` dry run with a key check beside it MUST refuse a folder that holds any record, and so never replaces a `result.json`.
- **FR-003**: The folder MUST be checked before any step that can write into it. A refused dry run MUST NOT create, change or delete anything in the folder, and MUST name the folder and the file it found.
- **FR-004**: The plan of an earlier dry run MUST NOT count as a run; a production plan MUST therefore say that it is one of a dry run.
- **FR-005**: `factory` and `mg_evidence kit run` MUST keep what they do today; the factory gets a test that a dry run on a used run folder changes
  no byte.
- **FR-006**: Registered and real runs, their records and their exit codes MUST stay as they are.
- **FR-007**: Tests MUST use made-up folders: no live call, no key store, no recorded experiment.

### Key Entities

- **Record**: a file that a run leaves in its output folder: result, summary, manifest, request log, rows, plan or running state.
- **Practice record**: a record that says that its answers were made up.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each kind of record of a registered run, in the output folder and in the evidence folder, a dry run changes 0 bytes and ends with the code of a refusal.
- **SC-002**: The same for each kind of record of a real `real_validation` run, for all four commands that have a dry run, with and without practice answers, and
  with a key check beside them.
- **SC-003**: A repeated dry run in its own folder ends as the first one did.
- **SC-004**: A factory dry run on a folder with a sent song changes 0 bytes.

## Assumptions

- A folder is recognised by its records, not by its name.
- Copying a run's folder or asking before replacing it is out of scope.
- A key check alone (`--preflight yes` without a dry run) and a registered or real run are no dry runs; what they do with a used folder is out of scope.
- `mg_evidence run-all --resume` with development binaries on the folder of a stopped registered run is out of scope here; it has its own id, MG-5366.
