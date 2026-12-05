# Feature Specification: MG-644 Round 6 tooling bootstrap

**Feature Branch**: `feat/mg-644-r6-bootstrap` (spec directory `644-mg-644-round-6-tooling-bootstrap`)

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-644 (R6-001) Round 6 tooling bootstrap. Why: theme T1 (Experiment harness and evidence flow); enables the experiments of theme T1. Who: the engineering lead, feature agents and the research lead. Behaviour: the ledger accepts the Round 6 records without changing any historical record. Acceptance scenarios: All prior records unchanged; the Round 6 records are pending with predecessors mapped to MG IDs; id-map.json maps every R6 id to exactly one MG id and back and records the sha256 of experiments-r6.md; every governance and docs check green. Failure that must be detectable: Any historical record changes, or any Round 6 record fails `ledger.py validate`."

## Background

Round 5 is complete (MG-643 passed; 643 ledger records, `round5` declared). The research lead's Round 6 proposal
`docs/lab/round6/ledger-proposal.json` holds 184 features with placeholder ids R6-NNN and a batch order
(`mg_order`). The lead already mapped them to MG-644..MG-827 in that order and committed the Round 6 plan entries
(`docs/lab/engineering/rounds/round6/round6-plan.md`) and the id map (`docs/lab/engineering/rounds/round6/id-map.json`),
so every Round 6 feature can bind before the ledger is extended. This feature does for Round 6 what MG-612 did for
Round 5: it makes Round 6 the active plan, keeps the Round 5 plan byte for byte in the archive, lets the lead extend
the ledger with one command, and keeps every governance and docs check green before and after that extend. The
ledger write itself and the CLAUDE.md scope line are the lead's steps after this feature merges.

## Clarifications

### Session 2026-12-04

- Q: Keep the proposal-only keys? → A: Move them into `notes` as one line each; keep `speckit_prompts` as a note so agents find their prompts.
- Q: Copy experiments-r6.md? → A: No: it already lives at docs/lab/round6/experiments-r6.md and is never copied onto itself; its sha256 is recorded in docs/lab/engineering/rounds/round6/id-map.json as the preregistration freeze reference.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Round 6 becomes the active plan without losing Round 5 (Priority: P1)

The lead and every Round 6 agent read `docs/lab/engineering/autocreator.md` as the active specification. It must now
describe Round 6 (mission and rules from the research plan, the feature index and the 184 executable entries
MG-644..MG-827), while the Round 5 plan stays available, byte for byte, in the archive.

**Why this priority**: Every Round 6 feature reads the active plan; every Round 5 checker reads Round 5 text.

**Independent Test**: Compare the archive with the Round 5 plan at its plan revision; parse the active plan and find
exactly MG-644..MG-827 with entries equal to the Round 6 plan entries.

**Acceptance Scenarios**:

1. **Given** the repository after this feature, **When** `docs/lab/engineering/rounds/archive/autocreator-round5.md` is compared with the Round 5 plan at its plan revision, **Then** the bytes are identical (after newline normalization).
2. **Given** the active plan, **When** its feature entries are parsed, **Then** it defines exactly 184 IDs MG-644..MG-827, each once, in order, each with a dependency/slug/scope/acceptance line, and each entry equals the entry in `docs/lab/engineering/rounds/round6/round6-plan.md`; its feature index has one row per ID whose name equals the entry heading.
3. **Given** the six plan documents (round 1..5 archives plus the active plan), **When** they are read together, **Then** they define MG-001..MG-827 exactly once each, each in its own document's range.
4. **Given** an archive that differs from the Round 5 plan by one byte, or an active entry that differs from the Round 6 plan entries, **When** the Round 6 migration audit runs, **Then** it exits 1 and names the difference.

---

### User Story 2 - The lead extends the ledger with one safe command (Priority: P1)

The lead runs `ledger.py extend --round 6`, which appends the 184 Round 6 records as pending records (predecessors
mapped to MG IDs, slugs and spec paths from the active plan) and declares a `round6` block. It never alters an
existing record and refuses a second run. `extend --round 4` and `--round 5` keep their behaviour for fixture ledgers.

**Why this priority**: The acceptance "all prior records unchanged; the Round 6 records are pending with predecessors
mapped to MG IDs" is delivered by this command.

**Independent Test**: Run the command against a temporary copy of the live ledger: 643 -> 827 records, the first 643
serialize identically, a second run is refused, planted defects are refused without writing.

**Acceptance Scenarios**:

1. **Given** a copy of the 643-record ledger, **When** `extend --round 6` runs on it, **Then** the copy holds 827 records, the first 643 are canonically identical to before, the 184 new ones are `pending` with no checks, evidence or source revision, every predecessor is an earlier MG ID, each record's notes hold its R6 id and one line per proposal-only key (with `speckit_prompts`), and `ledger.py validate` reports the copy valid.
2. **Given** an already-extended copy, **When** the extend runs again, **Then** it exits non-zero, writes nothing and says the round was already appended.
3. **Given** a plan with a missing, duplicated or out-of-order Round 6 ID, an unknown or later predecessor, or a record that differs from the committed manifest `docs/lab/engineering/rounds/round6/ledger-append.json`, **When** the extend runs, **Then** it exits non-zero, names the problem and writes nothing.
4. **Given** a ledger without `round5` declared, **When** `extend --round 6` runs, **Then** it is refused.
5. **Given** the committed plan, **When** `ledger.py extend --round 6 --check-manifest` runs, **Then** it reports the manifest up to date (184 records, counts 643/184/827).

---

### User Story 3 - Every R6 id resolves to one MG id and back (Priority: P1)

Result files, prompts and the paper cite R6 ids; the ledger uses MG ids. The id map must be a bijection and record
the preregistration freeze reference.

**Independent Test**: Load the id map and the proposal; check counts, uniqueness both ways and the recorded sha256.

**Acceptance Scenarios**:

1. **Given** `docs/lab/engineering/rounds/round6/id-map.json`, **When** the Round 6 migration audit reads it, **Then** every proposal R6 id appears exactly once, maps to exactly one MG id in MG-644..MG-827, every MG id appears exactly once, and the mapping equals the one recomputed from the proposal's `mg_order`.
2. **Given** the id map, **When** its `experiments_r6_sha256` is compared with the sha256 of `docs/lab/round6/experiments-r6.md`, **Then** they are equal; a mismatch exits 1 naming the freeze reference.
3. **Given** an id map with a duplicated MG id or a missing R6 id, **When** the audit runs, **Then** it exits 1 and names the id.

---

### User Story 4 - Governance and docs checks stay green in both ledger states (Priority: P1)

Before the extend (643 records, Round 6 planned) and after it (827 records, simulated on a copy), the ledger
validator, the Round 3, 4 and 5 migration audits, the final reconciliation and the evidence index work, and every
`governance.*` and `docs.*` test passes.

**Acceptance Scenarios**:

1. **Given** the committed 643-record ledger and the Round 6 active plan, **When** `ledger.py validate` and `ctest -R "^(governance|docs)\."` run, **Then** both pass and MG-644..MG-827 are reported as planned, not appended.
2. **Given** a simulated extended ledger copy, **When** the Round 6 and Round 5 migration audits run on it, **Then** both pass; the Round 5 audit sets aside the later Round 6 records instead of reporting them.
3. **Given** a simulated extended copy in which one historical record field was changed, **When** the Round 6 migration audit runs, **Then** it exits 1 naming the record.
4. **Given** the repository after this feature, **When** the Round 6 path rules are checked, **Then** no Round 6 engineering text names the retired `docs/round6/` path, every reference to the active plan is `docs/lab/engineering/autocreator.md`, and the engineering outputs (id map, append manifest) are under `docs/lab/engineering/rounds/round6/`; a planted violation exits 1.

### Edge Cases

- `extend --round 7` (unsupported round): refused with exit 2 naming the supported rounds 4, 5 and 6.
- Plan documents in older fixtures without the Round 5 archive: the Round 5 checks fall back to the active plan as before.
- The proposal changes after the plan entries were generated: the migration audit reports the entry or id-map difference rather than passing.
- experiments-r6.md changes after the freeze: the sha256 mismatch is reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Round 5 plan MUST be archived byte-identical as `docs/lab/engineering/rounds/archive/autocreator-round5.md`.
- **FR-002**: `docs/lab/engineering/autocreator.md` MUST become the Round 6 plan: title and planning line name Round 6 and MG-644..MG-827; mission and rules taken from `docs/lab/round6/round6-plan.md`; a feature index with one row per Round 6 ID; the 184 entries exactly as in `docs/lab/engineering/rounds/round6/round6-plan.md`.
- **FR-003**: The ledger tool MUST read six cumulative plan documents (round 1..5 archives and the active plan) when the Round 5 archive exists.
- **FR-004**: `ledger.py extend --round 6` MUST append MG-644..MG-827 as pending records after the 643 prior records, checked against the committed manifest, declare `round6` (baseline 643, new 184, digest of the prior records) and refuse a second run, a ledger without `round5`, and any manifest or plan mismatch, writing nothing on refusal.
- **FR-005**: `ledger.py extend --round 6 --write-manifest` MUST write `docs/lab/engineering/rounds/round6/ledger-append.json` (format `midigenesis.round6.ledger_append_provenance`, counts 643/184/827); `--check-manifest` MUST report it current.
- **FR-006**: A Round 6 migration audit, `python -I scripts/round6_migration_check.py check`, MUST verify FR-001, FR-002, the id map (bijection, equality with the proposal mapping, experiments-r6.md sha256), the manifest, the ledger in both states (pre-extend: exactly 643 records and no `round6`; extended: 827 records, prior records unchanged against the baseline revision), the Round 6 path rules, and run the ledger validator and the Round 5 audit; exit 0 OK, 1 problems, 2 unreadable input.
- **FR-007**: The Round 5 migration audit and the final reconciliation MUST read the Round 5 archive when it exists and accept later Round 6 records when the ledger declares `round6`.
- **FR-008**: Existing tests that refuse `--round 6` or expect five plan documents MUST be updated; `extend --round 7` is the new unsupported example.
- **FR-009**: The research register check MUST accept Round 6 IDs (MG-644..MG-827).
- **FR-010**: Nothing in this feature contacts a provider or the network (zero outbound connections, 0 USD); all tools run with `python -I`, standard library only; no C++ or CMake product change, so the Qt-free core is untouched.
- **FR-012**: Every Round 6 record MUST carry its research id and each proposal-only key of its proposal record (`speckit_prompts`, `paper_claims`, `theme`, `experiments`, `evidence_expected`, `files`, `kind`, `cost`) as one line each in `notes` (first `R6 id: R6-NNN`, then `R6 proposal <key>: <value>` per key present, in the order listed; string values verbatim, other values as compact JSON), so an agent finds its prompts from the ledger; these notes are proposal data, never listed as autonomous decisions in the owner review.
- **FR-013**: The id map MUST record the sha256 of `docs/lab/round6/experiments-r6.md` as the preregistration freeze reference, computed over the committed text (line endings normalized to LF, so a Windows checkout with CRLF reproduces it); the file is never copied.
- **FR-014**: The Round 6 path rules apply to the active plan, every file under `docs/lab/engineering/rounds/round6/` and the research plan, prompts and preregistration under `docs/lab/round6/` (read only): (a) `docs/round6/` not preceded by `lab/` is a retired-path reference unless it directly follows the word "retired" (text describing the rule); (b) every path token ending in `autocreator.md` must be exactly `docs/lab/engineering/autocreator.md`; (c) none of the engineering output names (`results/`, `evidence-build.json`, `id-map.json`, `claim-table-rules.md`, `evidence-release/`, `ledger-append.json`, `final-reconciliation.md`) appears directly after `docs/lab/round6/`, and the id map and append manifest exist under `docs/lab/engineering/rounds/round6/` and not under `docs/lab/round6/`.
- **FR-011**: This feature writes neither the repository ledger nor CLAUDE.md; the lead runs the real extend, the evidence index, the owner review and the scope line after the merge.

### Key Entities

- **Plan document**: one of the six cumulative AutoCreator files; each defines a contiguous ID range.
- **Append manifest**: the committed list of the 184 pending records the extend must append.
- **Round 6 block**: the ledger key `round6` (baseline revision, counts, prior-record digest, plan paths, scope note).
- **Id map**: R6 id <-> MG id with batch and proposal-only keys, plus the experiments-r6.md sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 643 of 643 prior records are canonically identical before and after a simulated extend.
- **SC-002**: 184 of 184 Round 6 records are pending and pass `ledger.py validate` after a simulated extend.
- **SC-003**: 184 of 184 R6 ids map to exactly one MG id and back; the recorded experiments-r6.md sha256 matches.
- **SC-004**: 100% of `governance.*` and `docs.*` tests pass in the Release test preset.
- **SC-005**: Each planted defect (changed historical record, archive byte change, id map duplicate, sha mismatch, retired path) is detected by a failing check.

## Assumptions

- The Round 5 plan revision is c74d5ff2 (the MG-612 commit); `docs/lab/engineering/autocreator.md` at HEAD is the same blob (moved, unchanged).
- The proposal-only keys also stay in the id map; each plan entry carries a research id and Spec Kit prompts reference line, from which the record notes are built (Clarification Q1).
- Round 6 declares no real-validation sub-gate (owner: every Round 6 feature agent-completable).
- Traceability: ledger record MG-644 (research id R6-001, theme T1); the proposal lists no paper claim reasons for it, so no inventory.md row applies.
- The predecessor MG-643 has passed; this feature has no unrecorded predecessor.
