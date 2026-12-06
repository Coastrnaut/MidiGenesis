# Feature Specification: MG-732 parity follow-ups (export originality screen, consent store, audit rows)

**Feature Branch**: `feat/mg-887-893-amend1206b` (group branch, slot 2)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-893 (engineering amendment followups1206b). The divergences the MG-732 parity report
(docs/lab/reference/cli/parity-report.md) lists for engineering: (1) `studio export --originality-screen`; (2) consent
stored twice (CLI in the song's view preferences, GUI in the Qt ConsentStore); (3) the 11 rows of "Studio action audit
rows the parity map disagrees with". Dependencies MG-732, MG-694, MG-651, MG-652.

**Scope note (lead decision 2026-12-06, reversible, cycle-time rule 7)**: MG-893 covers US1 and US3 only. US2 (one
consent store, FR-004, SC-004) is split into MG-896 (first named MG-893b), added in amendment followups1206b; its text stays below
for reference and is out of scope here.

## Clarifications

### Session 2026-12-06

- Q: Is `--originality-screen` allowed with formats other than `package`? → A: No: any other format is a usage error
  (exit 2) and nothing is written; with `--dry-run` it lists the bundle folder only (autonomous default: the option only
  means something for the bundle).
- Q: Where is the reason for a kept audit disagreement recorded? → A: In the parity map (`docs/lab/reference/cli/parity-map.json`)
  as an optional `audit_reason` string on the IA entry; the parity check fails on a disagreement row whose entry has no
  `audit_reason` and on an `audit_reason` whose entry no longer disagrees (stale), and the report section shows the reason.
- Q: When is a disagreement row corrected rather than kept with a reason? → A: A map is corrected only where it is wrong
  against the code (the studio action really is or is not reachable through the named command); every other row is kept
  with a reason that names why the audit's command is not a parity seam.
- Q: Is the single consent store (US2, FR-004) built in MG-893? → A: No. It changes the studio window's consent security
  store (Qt ConsentStore) and the song workspace's consent preferences, which today hold disjoint scopes (CLI mock and
  replay, GUI remote providers). Conservative reversible lead decision: US2/FR-004/SC-004 are parked with their tasks
  open and proposed to the lead as a split id (MG-896 (first named MG-893b)); MG-893 delivers US1 and US3 here and cannot be marked pass
  until FR-004 is delivered or re-scoped by the lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export the studio window's bundle headless (Priority: P1)

An engineer or agent exports a song as a production bundle from the command line and gets the same bundle the studio
window writes, including the originality screen report.

**Why this priority**: the parity golden test today has to skip originality_screen.json; experiments that export
headless cannot produce the studio's bundle.

**Independent Test**: `cli.r6_studio_export_originality`, `cli.r6_parity_golden`.

**Acceptance Scenarios**:

1. **Given** a song, **When** `studio export --format package --originality-screen` runs, **Then** the bundle contains
   originality_screen.json, manifest.json lists it, and every bundle file equals the bundle the studio window's export
   path writes for the same song (no compose request recorded, as for a workspace revision).
2. **Given** the same command without the option, **When** it runs, **Then** the output is byte-identical to before.
3. **Given** `--originality-screen` with a format other than `package`, **When** it runs, **Then** it is a usage error
   (exit 2) and nothing is written.

---

### User Story 2 - One consent store for both routes (Priority: P2) - out of scope: split into MG-896 (first named MG-893b)

Consent recorded through the CLI or the studio window is read by both, none is lost on migration and none is granted
silently.

**Why this priority**: consent is a security rule; two stores can disagree.

**Independent Test**: `cli.r6_consent_single_store`.

**Acceptance Scenarios**:

1. **Given** consent recorded through either route, **When** the other route checks consent for the same provider
   scope, **Then** it reads the same grant.
2. **Given** existing consents in either store, **When** the single store is introduced, **Then** every existing grant
   is still found and no new grant appears.

---

### User Story 3 - Every audit disagreement has a recorded reason (Priority: P1)

An engineer reading the parity report sees, for every studio action where the studio action audit and the parity map
disagree, either a corrected map or the reason both readings stand.

**Why this priority**: unexplained rows read as open defects and hide new ones; a reason that outlives its disagreement
misleads.

**Independent Test**: `governance.r6_cli_parity`.

**Acceptance Scenarios**:

1. **Given** the parity map and the studio action audit map, **When** the parity check runs, **Then** every row where
   the audit names a studio command the parity map does not show as a seam is either corrected in one of the maps or
   carries a recorded reason, and the report section lists each row with its reason.
2. **Given** a disagreement row without a reason (planted), **When** the check runs, **Then** it fails naming the row.
3. **Given** a reason on an IA item whose rows agree (planted stale reason), **When** the check runs, **Then** it fails
   naming the item.

### Edge Cases

- A song without the material the screen needs: the originality screen writes its documented `not_screened` outcome, as
  in the studio window (no reference picker), never a guessed result.
- `--dry-run` with `--originality-screen`: lists the bundle folder only, writes nothing (as today).
- Consent in a store that is damaged: fail closed (no consent), as both routes do today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio export` MUST accept a boolean `--originality-screen` (script param `originality_screen`), valid
  only with `--format package`, that sets the bundle's originality screen option exactly as the studio window does (no
  reference sources, so the report's outcome is `not_screened`); with any other format it is the usage error
  `studio.usage.originality_screen` (exit 2) and nothing is written.
- **FR-002**: Without the option, every existing `studio export` output MUST stay byte-identical.
- **FR-003**: `cli.r6_parity_golden` MUST compare every bundle file, originality_screen.json included, with the option
  on; the parity map's export divergence becomes a seam or is removed with its reason.
- **FR-004**: Consent recorded through either route MUST be read by both, with no consent lost on migration and none
  granted silently (one store the source of truth, or a documented single reader). Out of scope for MG-893: split
  into MG-896 (first named MG-893b) (lead decision 2026-12-06).
- **FR-005**: Every audit disagreement row MUST be resolved by correcting the audit map or the parity map, or kept with
  a recorded reason (`audit_reason` on the parity map IA entry); the report section MUST list only rows with a reason, and the parity check MUST fail on a row
  without one and on a reason that no longer matches a disagreement.
- **FR-006**: The generated CLI documents (catalog, cli.md, parity report, audit report) MUST be regenerated.

### Key Entities

- **Parity map IA entry**: kind, command, routes, reason, and an optional `audit_reason` (non-empty string) present
  exactly when the audit map names a studio command that the entry does not show as a seam.
- **Consent grant**: scope (provider, destination, model), actor, time; never a secret or prompt text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of bundle files equal between the headless export with the option and the studio window's export
  path for the golden song.
- **SC-002**: 0 bytes change in existing export outputs without the option.
- **SC-003**: 0 unexplained audit disagreement rows (of the 11 listed before this feature: 1 corrected in the audit
  map, 10 kept with a reason) and 0 stale reasons.
- **SC-004**: Consent recorded through either route is read by both (2 of 2 directions). Out of scope: MG-896 (first named MG-893b).

## Assumptions

- The studio window's bundle path differs from the headless one only in the originality screen option and the compose
  request; a workspace revision stores no compose request, so none is recorded headless (MG-732 research R2).
- Offline: no provider is contacted; consent tests use mock and replay scopes.
- The consent part (US2, FR-004) touches the consent security store of the studio window (Qt) and the song workspace;
  it is parked for a lead decision on the single store (proposed split id MG-896 (first named MG-893b)), see Clarifications.
