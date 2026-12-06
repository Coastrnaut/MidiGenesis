# Feature Specification: Key-estimate `as` profile with verified values

**Feature Branch**: `feat/mg-745-876-theory-followons`

**Created**: 2026-12-06

**Status**: Blocked at plan (primary source not verifiable offline; see plan.md "Blocker"). Deferred past Round 6
(owner decision via the PM, 2026-12-06: "Defer past Round 6"; Albrecht and Shanahan 2013 is closed access; amendment
followups1206b). To unblock: see plan.md "To unblock".

**Input**: User description: "MG-876. Key-estimate `as` profile with verified values (MG-736 B1 follow-up)."

**Ledger**: MG-876 (engineering amendment followups1205; no research id). Kind: build. Cost: offline, 0 USD.
Predecessors: MG-736 (single key-estimate module), MG-651, MG-652.

## Why

MG-736 shipped one key-estimate module with the Krumhansl-Kessler (`kk`) and Temperley 1999 (`temperley`) profiles and
Pearson matching. Its red team (findings 1 and 5, lead decision B1) held back the Albrecht and Shanahan 2013 (`as`)
profile because its twelve-plus-twelve values had not been checked against the published paper. A key profile entered
from memory or from a secondary copy can silently shift every key estimate that uses it, so the values must equal the
published ones digit for digit, with the source, page and table recorded beside them.

**Who**: experiment runners and theory checkers in Round 6 that select a key profile, and people and agents using the
key options of the CLI and MCP tools.

## Clarifications

### Session 2026-12-06

- Q: What counts as verification? → A: the 24 values (12 major, 12 minor) compared verbatim with the table of the
  primary 2013 article (Music Perception 31(1), doi:10.1525/mp.2013.31.1.59) by a person or agent who read that table;
  a secondary copy (a later paper, a code library, a web page) never counts.
- Q: What happens if the primary source cannot be read? → A: the feature stops at plan with a blocker note; `as` stays
  refused everywhere (`key.unknown_option`) and nothing else changes.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Select the `as` profile with verified values (Priority: P1)

A key-estimate caller selects `profile: as` and gets a key from the published AS 2013 profile with Euclidean matching on
sum-normalised vectors, reported as "a whole-passage procedure with the AS 2013 profile and Euclidean matching; not the
AS 2013 first/last-eight-measures model".

**Independent Test**: `core.r6_key_as_profile_verified`.

**Acceptance Scenarios**:

1. **Given** the verification fixture (source, page, table, 24 values, checker), **When** the test compares it with the
   module's `as` table, **Then** every value is equal.
2. **Given** the worked passages 12a, 12b and 12d of the frozen theory definitions, **When** `as` is selected, **Then**
   the Euclidean distances equal the values recorded in MG-736's spec section "Deferred to MG-876" (re-derived and
   recorded if the verified values differ from that variant).
3. **Given** `kk` or `temperley`, **When** any existing key test runs, **Then** its results are unchanged.

### User Story 2 - `as` stays refused until verified (Priority: P1)

Until this feature passes, no command, metric or MCP tool offers `as`; selecting it is refused with
`key.unknown_option`.

**Independent Test**: a scan of the option parsers and command schemas for `as` (part of `core.r6_key_modes`).

**Acceptance Scenarios**:

1. **Given** `profile: as` before this feature passes, **When** a caller asks for it, **Then** it is refused with
   `key.unknown_option` and nothing is computed.

### Edge Cases

- The paper's model reads the first and last eight measures only; this module reads the whole passage. The caveat is
  stated in every result's metadata and in the contract.
- Ties and undefined input follow the frozen D7 rule of MG-736 (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The `as` profile values MUST equal the 24 values of the primary 2013 source, recorded in a verification
  fixture with source, doi, page, table, values and the checker's name.
- **FR-002**: `as` MUST use Euclidean matching on sum-normalised vectors and report its matching rule and the
  whole-passage caveat in the result metadata.
- **FR-003**: Until FR-001 is met, `as` MUST be refused with `key.unknown_option` by every caller (CLI, MCP, metrics).
- **FR-004**: The `kk` and `temperley` Pearson modes MUST stay byte-identical.
- **FR-005**: The source MUST be listed in the engineering source register and the research-review inventory.
- **FR-006**: Offline, deterministic, Qt-free core; no provider contact.

### Key Entities

- **Verification fixture**: source, doi, page, table, major[12], minor[12], checker, date.

## Success Criteria *(mandatory)*

- **SC-001**: 24 of 24 values equal the primary source.
- **SC-002**: the 12a, 12b and 12d worked values match to 1e-6.
- **SC-003**: 0 existing key results change.
- **SC-004**: before verification, 100% of `as` requests are refused.

## Assumptions

- The values are not read from secondary sources, memory or code libraries (lead decision, conservative).
