# Feature Specification: Stored Round 5 critique subset read through the R6-220 corpus loader

**Feature Branch**: `feat/mg-672-stored-critique-subset`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-672 (R6-160), preamble S1. Stored Round 5 critique subset read through the R6-220 corpus loader. Why: theme T27 (Critique and explanation faithfulness); informs paper reasons C04-R3, C06-R4 (inventory.md; moves no claim reason). Who: the engineering lead, feature agents and the research lead. Behaviour: the stored-critique arm of E48 uses a frozen, provenance-recorded subset of real stored critiques at 0 USD, read through the one corpus loader. Acceptance: Manifest lists every item with its R6-220 census row, source path and sha256; census rows of critique type that were not selected are listed with the reason; the item count is stated (small n is reported, not padded). Failure that must be detectable: An item lacks its fact list or source hash, an item is not in the R6-220 census, or a new provider call is made. Any of these means not done."

## Context

Experiment E48 (critique checker validity, stored-critique support and explanation consistency) describes, in its
stage 2, what share of real stored LLM critique statements is supported by the facts the critic was given. That arm
needs a fixed set of real critiques, each paired with the exact fact list it was written against, frozen before E48
runs so that the stored-critique count is fixed at registration. Round 5 recorded LLM data is read in Round 6 only
through the R6-220 recorded-plan corpus loader (MG-664) and its source census; this feature selects the stored
critiques through that loader and freezes them as a manifest. It spends 0 USD, contacts no provider and copies no
raw transcript.

The feature informs paper reasons C04-R3 and C06-R4 as a data foundation (docs/lab/round6/inventory.md, Pillar P3
rows C04 R3 and C06 R4); it moves no claim reason. Traceability: ledger record MG-672 (R6 id R6-160, predecessors
MG-644 bootstrap and MG-664 corpus loader); consumer: E48 via R6-164 (MG-804).
"Critique" here means an LLM text that judges a song plan against a stated list of measured facts and proposes
changes (the MG-642 real-song stages S5a "First critique" and S5b "Final critique as an MGL diff"). "Census row"
means a record identity yielded by the corpus loader together with its source id as listed in the committed R6-220
source census.

## Clarifications

### Session 2026-12-04

- Q: Too few items? → A: Report the count; E48 treats this arm as descriptive in any case.
- Q: Credentials or request ids? → A: Never copied; request ids hashed.
- Q: Labels? → A: None added by hand; the checker labels statements at run time in E48.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
- Q: Is the stored critique text copied into the manifest? → A: No (reversible lead decision, the conservative option under the privacy rule): each item is referenced by source path, a pointer into the source and the item sha256; E48 reads the text from the source through the loader-provided path and verifies the hash. Only the offline-measured guard facts are copied.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Frozen, provenance-recorded stored-critique subset (Priority: P1)

The research lead (or the E48 feature agent) opens the frozen stored-critique manifest and finds every selected
critique item with the fact list it was given, the census row it comes from, its source file path and the sha256 of
that file and of the item itself, the recorded model and date label, and a redaction note. The item count is stated.

**Why this priority**: E48's stored-critique arm cannot run without it; without a frozen subset its n could change
after registration.

**Independent Test**: run `governance.r6_critique_stored_corpus`; it regenerates the subset through the corpus loader
and requires it to equal the committed manifest, and checks every item's facts, hashes and census row.

**Acceptance Scenarios**:

1. **Given** the committed Round 5 evidence and the committed R6-220 census, **When** the subset is regenerated
   through the corpus loader, **Then** it equals the committed manifest and every item lists its census row (record
   identity and source id), source path, source sha256, item sha256, fact list and the label `recorded <model> <date>`.
2. **Given** the committed manifest, **When** its item count is read, **Then** it states n equal to the number of
   listed items and notes that the small n is reported as is (no padding, no synthesised items).
3. **Given** the committed manifest, **When** each item's cited fact ids are compared with its fact list, **Then**
   every cited id either occurs in the fact list given to that critique or is listed in the item's unmatched ids
   (kept as recorded, never dropped or corrected).

---

### User Story 2 - Census rows not selected are accounted for (Priority: P2)

A reviewer checks that nothing critique-like in the census was silently dropped: every census row of the MG-642 stage
type that was not selected, and every other census source, is listed with the reason it holds no selectable stored
critique.

**Why this priority**: a selection without its exclusions cannot be audited; it guards against cherry-picking.

**Independent Test**: the governance test compares the not-selected list with the loader's records and the census
sources.

**Acceptance Scenarios**:

1. **Given** the census lists the MG-642 stage records, **When** the manifest is checked, **Then** every stage record
   that is not a selected critique appears in the not-selected list with a non-empty reason.
2. **Given** the census lists sources of other kinds (MG-286 cells and calls, MG-375 calls and result summaries, the
   MG-201 client session, run metadata), **When** the manifest is checked, **Then** each such source appears in the
   not-selected list with a non-empty reason.

---

### User Story 3 - Detectable failure (Priority: P1)

The lead relies on the governance test to fail when the subset is not trustworthy.

**Why this priority**: the failure line of the feature; any of these means not done.

**Independent Test**: negative self-tests on temporary copies of the manifest.

**Acceptance Scenarios**:

1. **Given** a manifest copy in which one item has an empty fact list, **When** the check runs, **Then** it fails
   naming that item.
2. **Given** a manifest copy in which one item's source sha256 is missing or differs from the file on disk, **When**
   the check runs, **Then** it fails naming that item.
3. **Given** a manifest copy in which one item names a record identity that the corpus loader does not yield (not in
   the census), **When** the check runs, **Then** it fails naming that item.
4. **Given** the selection and check code, **When** the governance test scans it, **Then** it finds no network,
   socket, HTTP or provider-client use and no path to recorded evidence other than those handed out by the corpus
   loader; a planted network import in a scanned copy makes the scan fail.

### Edge Cases

- A critique stage that was refused or marked unusable: not selected; listed with its reason.
- A critique whose cited fact id is not in its fact list: kept as recorded (it is real data E48 must judge), with the
  unmatched id listed on the item; it does not fail the check.
- The stored critique text changes on disk: the item sha256 or source sha256 no longer match; the check fails.
- The census is regenerated with a different record set: the manifest's census sha256 differs; the check fails.
- Zero items found: the manifest states n = 0 and the check still passes structurally; E48 then reports the arm as
  not estimable (outside this feature).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The subset MUST be selected only through the R6-220 corpus loader: record identities, source ids, file
  paths and file hashes come from the loader; no other reader of recorded evidence is added.
- **FR-002**: The subset MUST contain every stored critique text that has the fact list it was given: each finding of
  MG-642 S5a and each change of MG-642 S5b, each with the S4 guard facts (ids F1..Fn in S4 order) that the critic was
  given, plus any other critique the census lists. MG-375 result files and wire logs, MG-286 cells and calls, the
  MG-201 client session and run metadata hold no stored critique text (only counts, usage, status, metrics and the
  `critique_stop` code); they are not selected and are listed under FR-005.
- **FR-003**: Each item MUST record: item id, census row (record identity and source id), stage key and title, index
  within the stage, source path, source sha256, item sha256, a pointer to the item inside the source, the full fact
  list (id, text, flagged), the fact source path and sha256, the cited fact ids, any cited id absent from the fact list,
  the label `recorded <model> <date>` and a redaction note.
- **FR-004**: The manifest MUST state the item count n, the number of critique texts the items come from, and a note
  that small n is reported as is.
- **FR-005**: The manifest MUST list every not-selected MG-642 stage record and every other census source with a
  non-empty reason.
- **FR-006**: The manifest MUST record the sha256 of the committed census file it was selected against, the corpus
  loader version and a basis line (recorded data only, 0 USD, no provider call).
- **FR-007**: The manifest MUST NOT copy reply text, prompt text, request ids, idempotency keys or credentials; items
  are referenced by path, pointer and sha256. Request ids are never copied (if ever needed they are hashed).
- **FR-008**: `governance.r6_critique_stored_corpus` (run with `python -I`) MUST fail when an item lacks its fact list
  or a hash, when an item is not in the census, when the committed manifest differs from its regeneration, or when the
  scanned code uses a network or provider client; it MUST include negative self-tests for each.
- **FR-009**: No product code changes: data, scripts, docs and test registration only; mg_core stays Qt-free and
  offline behaviour is unchanged.
- **FR-010**: The manifest MUST carry no hand-made support, faithfulness or quality labels on items; statements are
  labelled only at run time by the E48 checker.
- **FR-011**: The feature MUST make zero outbound connections and spend 0 USD: no provider, network or LLM client is
  used by its selection or check code.

### Key Entities

- **Stored-critique manifest**: the frozen subset; header (schema, feature ids, loader version, census sha256, basis,
  n), items, not-selected rows.
- **Item**: one critique finding or diff change with its provenance and fact list.
- **Fact list**: the offline-measured guard facts (id, text, flagged) the critic was given.
- **Not-selected row**: a census record or source with the reason it was not selected.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of items carry a non-empty fact list, a source sha256, an item sha256 and a census row that the
  corpus loader yields.
- **SC-002**: 100% of MG-642 stage records and census sources are either selected or listed as not selected with a
  reason.
- **SC-003**: The committed manifest equals its regeneration byte for byte (line endings normalised).
- **SC-004**: Each of the four planted failures (empty facts, wrong hash, unknown record, network use) makes the
  governance test fail; the unmodified manifest passes.
- **SC-005**: 0 USD spent and 0 provider calls made by this feature.

## Assumptions

- The committed R6-220 census and loader (MG-664) on main are the authoritative record of what is stored.
- Fact ids F1..Fn are assigned in S4 fact order, as the MG-642 runner did when it built the S5a and S5b requests.
- The S5b critic also received the S5a text as an unverified first critique; that text is not a fact and is not part
  of S5b's fact list.
- E48 (R6-164) reads the item text from the source by path and pointer, verifying the item sha256.
