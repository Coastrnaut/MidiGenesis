# Feature Specification: run-all refuses a closure with a sealed or paid entry (MG-2084)

**Feature Branch**: `feat/g-evidence-checks` (spec folder `specs/2084-mg-2084-evidence-checks-mg-evidence-system-guard`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2084, evidence checks (mg_evidence), system: guard. AC-1: Sealed means an entry whose
recorded status is not_run holdout_sealed; paid means an entry whose run of record has provider spend. run-all refuses a
closure containing either before any sub-run, reading only status records. A single-entry run reads the stored records
of its dependencies. Unsealing stays an owner decision."

Source: ledger MG-2084 (CAP-0485; source units R-IDEA-43319, R-IDEA-44238:res1; nearest MG-1079). Backlog plan entry
in docs/lab/engineering/backlog/plan.md (MG-2084).

## Clarifications

### Session 2026-12-20

Autonomous run (lead brief): each question was answered with the recommended default and recorded as a reversible
agent decision.

- Q: Should a registered run (`--bin-root`) refuse when the default status records file is missing? → A: No. A missing
  default file means no entry is sealed or paid by record, in every mode; the repository root of a run of record always
  carries the results registry (CTest governance.r6_results_registry checks it), and planted development roots keep
  working. A file named with `--status-records` that is missing is an error (exit 3).
- Q: Does a run that passes the guard record anything new in its outputs? → A: No. The guard writes nothing and adds
  no field to plan, summary or journal, so outputs stay byte-identical (FR-008).
- Q: Where does the guard sit relative to the registry and preflight checks? → A: After the registry and `--only` are
  read and before the preflight, the output folder or any entry starts; dry runs skip it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - run-all never re-runs a sealed entry (Priority: P1)

An operator starts `mg_evidence run-all` (all entries, or `--only Exx`). The set of entries that run would execute is the
closure: the `--only` entry plus everything it depends on, or every registry entry when `--only` is absent. When the
status records say any entry of that closure is sealed (status `not_run`, reason `holdout_sealed`), the command stops
before it writes anything or starts any entry, and names the sealed entries.

**Why this priority**: a sealed entry reads the holdout; running it would open the holdout, which only the owner may
decide.

**Independent Test**: a planted root whose registry has E01 and E02 (E02 depends on E01) and whose status records mark
E01 sealed; `run-all --only E02 --dev-bin <dir> --out <dir>` is refused and the output folder is not created.

**Acceptance Scenarios**:

1. **Given** status records marking E01 `not_run` / `holdout_sealed` and E02 depending on E01, **When** run-all runs
   with `--only E02`, **Then** it exits 7 with error code `evidence.refused.sealed`, the message names E01, and no
   output folder, journal or entry folder exists afterwards.
2. **Given** the same records, **When** run-all runs with no `--only`, **Then** it is refused the same way.
3. **Given** the same records, **When** run-all runs with `--only E03` where E03's closure does not hold E01, **Then**
   the guard does not refuse it (any later outcome is the existing run-all behaviour).
4. **Given** an entry recorded `not_run` with any other reason (or no reason), **When** run-all runs, **Then** that entry
   is not treated as sealed.

---

### User Story 2 - run-all never re-runs a paid run of record (Priority: P1)

When the status records say an entry of the closure has a run of record with provider spend (a recorded
`provider_spend_usd` above zero), run-all stops before any sub-run, the same way, and names the paid entries.

**Why this priority**: re-running a paid entry spends money without a new owner cap and would overwrite nothing but
would duplicate a run of record.

**Independent Test**: planted status records give E01 `provider_spend_usd: 0.42`; `run-all --only E02` is refused with
`evidence.refused.paid`.

**Acceptance Scenarios**:

1. **Given** E01 recorded with `provider_spend_usd` 0.42, **When** run-all runs with `--only E02`, **Then** it exits 7
   with `evidence.refused.paid` naming E01 and nothing is written.
2. **Given** E01 recorded with `provider_spend_usd` 0, **When** run-all runs, **Then** E01 is not paid.
3. **Given** a closure with both a sealed and a paid entry, **When** run-all runs, **Then** the refusal code is
   `evidence.refused.sealed` (sealed is checked first) and the message names both lists.

---

### User Story 3 - a single-entry run reads its dependencies' stored records (Priority: P2)

`mg_evidence run --entry Exx` runs one entry and never re-runs its dependencies; it only reads their stored records.
So a sealed or paid dependency does not refuse it. The entry itself is refused when it is sealed or paid.

**Why this priority**: keeps single-entry work possible on top of stored results while still never opening the
holdout or spending through the entry itself.

**Independent Test**: planted root and status records; `run --entry E01` (sealed) is refused before any output is
written; `run --entry E02` (depends on sealed E01) is not refused by the guard.

**Acceptance Scenarios**:

1. **Given** E01 sealed, **When** `run --entry E01` runs, **Then** it exits 7 with `evidence.refused.sealed` before the
   output folder is created.
2. **Given** E01 sealed or paid and E02 depending on E01, **When** `run --entry E02` runs, **Then** the guard does not
   refuse it.

### Edge Cases

- The status records file named with `--status-records` cannot be read or is not JSON with an `entries` list: the
  command exits 3 (`evidence.io.status_records`) before anything is written.
- The default status records file (the results registry under `--root`) does not exist: no entry is sealed or paid by
  record, and the commands behave as before (development roots without results).
- An entry in the closure has no status record: it is neither sealed nor paid.
- `provider_spend_usd` that is not a number is treated as a malformed record (exit 3), so a typo never hides spend.
- `--dry-run` only prints the plan and starts nothing; the guard does not apply to it.
- `--resume` is refused the same way as a new run when the closure is sealed or paid.
- There is no flag that overrides the guard; unsealing stays an owner decision made in the records.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An entry is **sealed** when its status record has `status` `not_run` and `reason` `holdout_sealed`; any
  other status or reason is not sealed.
- **FR-002**: An entry is **paid** when its status record has a numeric `provider_spend_usd` above zero.
- **FR-003**: run-all computes its closure from the registry it runs (`--only` entry plus its transitive `depends_on`,
  else all entries) and, before writing any file or starting any entry (including `--resume`), refuses with exit 7 when
  the closure holds a sealed entry (`evidence.refused.sealed`) or else a paid entry (`evidence.refused.paid`); the
  message lists the sealed and the paid ids in registry order.
- **FR-004**: The guard reads only the status records: the file named by `--status-records FILE`, else
  `docs/lab/engineering/rounds/round6/results/registry.json` under `--root` when it exists. It reads no run folder, no
  manifest and nothing under a holdout folder.
- **FR-005**: `run --entry Exx` applies the same guard to the entry alone and accepts `--status-records FILE`; its
  dependencies are never re-run and their sealed or paid state never refuses it.
- **FR-006**: No option of either command overrides the guard.
- **FR-007**: A named status records file that is unreadable or malformed (no `entries` list, an entry without a string
  `id`, a non-numeric `provider_spend_usd`, two different records for one id) ends with exit 3 and code `evidence.io.status_records` before anything is
  written.
- **FR-008**: Without sealed or paid entries in the closure, run-all and run behave exactly as before (same outputs).

### Key Entities

- **Status record**: one object per entry in the `entries` list of a status records document (the results registry
  `mg.r6.results_registry/1` has this shape): `id`, `status`, `reason`, optional `provider_spend_usd`.
- **Closure**: the entries one run-all invocation would execute.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every planted case with a sealed or paid entry in the closure, 0 files are written and 0 entries are
  started, and the refusal names every such entry.
- **SC-002**: In every planted case without one, the guard refuses nothing.
- **SC-003**: The planted tests read no file outside their own work folder and the repository's test sources.

## Assumptions

- The guard trusts the records; recording E43 and E63 with reason `holdout_sealed` in the results registry is a
  records change owned by the lead and research, not part of this feature (the registry today records them `not_run`
  with no reason).
- Paid runs of record are recorded with `provider_spend_usd` in the status records; records without the field are not
  paid.
- Tests use synthetic planted roots only; nothing reads out/r6-holdout, the holdout backup or MidiGenesis-out.
