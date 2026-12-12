# Feature Specification: Budget profile for paid runs (MG-1079 slice B)

**Feature Branch**: `round8/mg-1079b-followups` (spec folder `specs/1111-mg-1079b-budget-profile`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1079b, allotted by the lead under cycle-time rule 7 (lead decision 2026-12-10, reversible): slice B of
MG-1079, that is User Story 5 of `specs/1079-mg-1079-share-cap-durable-reserve/spec.md` with FR-009, FR-010, FR-011, the
profile part of FR-012 (album-bible output limit) and FR-013 cases (11), (12), (13), (14), (16), (17); MG-1079's open
tasks T018-T022 (now marked "moved to MG-1079b" there). The data shapes are MG-1079's `data-model.md` (BudgetProfile
`mg.budget_profile/1`, ShareOpening `mg.share_opening/1`) and `contracts/budget-profile.md`; this spec refers to them and
adds only what slice B needs. Predecessors: MG-1079 (slice A: reservations, limit report, deadlines, truncation),
MG-1078 (authorization record).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-default decision.

- Q: Against which spend is the profile's combined cap compared? → A: Against this profile's own spend: the spent and
  reserved amounts of all the profile's share spend files plus the request's worst case. The key ring's own combined cap
  (1000 USD over the key-ring ledger) still applies unchanged beside it.
- Q: Where is a profile share's spend kept, so a study never mixes with the RC1 shares? → A: In a share spend file named
  from the profile id and the share, `budget-<profile_id>-share-<share>.jsonl`, beside the key-ring ledger; the RC1
  files `r6-share-<share>.jsonl` are not read or written while a profile is given.
- Q: What happens to the opening-balance file with a profile? → A: The profile's `opening_balance_usd` is reported as
  the opening balance; the RC1 opening-balance file is neither read nor seeded while a profile is given.
- Q: Which hard stop does the key ring apply with a profile? → A: The profile's `end_utc`; the key-ring session takes it
  as its hard stop for that run (compiled 2026-12-12 23:59 EST otherwise), and the stop notice names the profile end.
- Q: When does a key label outside the profile stop the run? → A: At run start, when the key-ring ledger holds any key
  that is not removed and whose label is not in `key_labels` (`budget.profile_key_label`, nothing reserved or sent);
  removed keys keep their spend and are ignored.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A study's limits come from one profile file (Priority: P1)

The person running a paid study (for example the planned 400 USD study) writes its money and time limits in one budget
profile file and gives it to the paid-run tool. The tool then uses the profile's combined cap, share caps, end time,
opening balance, key labels and album-bible output limit instead of the compiled values. Without a profile everything
behaves exactly as before.

**Why this priority**: MG-1079 US5 / FR-009; the compiled values (1000 USD combined cap, 2026-12-12 23:59 EST hard stop)
belong to the RC1 window and cannot serve a later study.

**Independent Test**: mock runs with a planted profile (combined cap 400 USD, end 2027-01-31) and mock runs without one
whose outputs are compared byte for byte with the outputs before this feature.

**Acceptance Scenarios**:

1. **Given** no profile, **When** a mock run executes, **Then** its outputs (dry-run, result, preflight, dispatch lines)
   are byte-identical to the same run on the predecessor commit (MG-1079 US5-1, SC-005).
2. **Given** a profile with combined cap 400 USD and end 2027-01-31T04:59:00Z, **When** a request whose worst case would
   take the combined spend over 400 USD is prepared, **Then** it is refused with `budget.over_combined` and nothing is
   sent; **When** the clock is at or after the end, **Then** every dispatch is refused with `budget.campaign_ended`
   (MG-1079 US5-2).
3. **Given** a profile whose share cap is 50 USD, **When** a run selects that share and its worst case passes 50 USD,
   **Then** it is refused with `budget.over_share`.
4. **Given** a profile file that is malformed (unknown field, duplicate key, bad number, share caps summing above the
   combined cap, bad end time, too many key labels, a ledger name with a path separator, album limit out of range),
   **When** the tool reads it, **Then** the run stops with `budget.profile_invalid` naming the field, before anything is
   reserved or sent.

---

### User Story 2 - Owner-only shares stay closed until the owner opens them (Priority: P1)

A profile may mark a share owner-only (for example a reserve). No command-line flag and no profile field alone can use
it. It opens only through an opening entry, appended to the profile's own ledger, that quotes the owner and records when
the owner said it.

**Why this priority**: MG-1079 US5-3 / FR-010; R8F39 "owner-only data caps" and "F39 owner-only cap config change cannot
be authorized by study file".

**Independent Test**: planted profiles and planted profile ledgers with and without a matching opening entry.

**Acceptance Scenarios**:

1. **Given** a profile whose share `reserve` is owner-only and no opening entry, **When** a run selects `reserve`,
   **Then** it is refused with `budget.owner_only_share` before anything is reserved or sent.
2. **Given** the same profile and an opening entry for `reserve` whose profile SHA-256 equals this profile's SHA-256,
   **When** a run selects `reserve`, **Then** it is accepted.
3. **Given** an opening entry for `reserve` made for a different profile SHA-256 (the profile was edited afterwards),
   **When** a run selects `reserve`, **Then** it is refused with `budget.owner_only_share`.
4. **Given** an opened share, **When** the run writes dispatch, result and wire lines, **Then** they carry the share name
   and the profile SHA-256 and never the owner quote.

---

### User Story 3 - Every dispatch names the profile it ran under (Priority: P2)

With a profile, every dispatch line records the profile's SHA-256 so a reader can tell which limits a paid request ran
under. Without a profile the dispatch line is unchanged.

**Why this priority**: MG-1079 US5-4 / FR-011.

**Independent Test**: dispatch lines of mock runs with and without a profile.

**Acceptance Scenarios**:

1. **Given** a profile, **When** a mock request is dispatched, **Then** its dispatch line carries
   `budget_profile_sha256` equal to the SHA-256 of the profile file's bytes.
2. **Given** no profile, **When** a mock request is dispatched, **Then** the dispatch line has no such field.

---

### User Story 4 - The album-bible output limit comes from the profile (Priority: P3)

The album-bible stage writes long output and its 4096-token limit was seen cutting it short (workload W07). A profile may
set a larger (or smaller) limit; the stage then asks for that many output tokens and its worst-case price uses the same
number.

**Why this priority**: MG-1079 FR-012 (profile part) and FR-013 case (16).

**Independent Test**: the stage table and the preflight worst case with and without a profile limit.

**Acceptance Scenarios**:

1. **Given** a profile with `album_bible_max_tokens` 8192, **When** an album run is planned, **Then** the album-bible
   stage's output limit is 8192 and its worst-case price is computed from 8192 output tokens.
2. **Given** no profile, or a profile without the field, **When** an album run is planned, **Then** the limit is 4096.

---

### Edge Cases

- Profile file missing or unreadable: the run stops with `budget.profile_invalid` (field `file`).
- Profile with a share whose name is also a compiled share (`research`, `engineering`): the profile's cap applies; the
  compiled caps are not consulted while a profile is given.
- Profile ledger missing: no share is open (owner-only shares refused); non-owner-only shares run normally.
- Profile ledger with a malformed line: the run stops with `budget.profile_invalid` (field `ledger`); a malformed ledger
  never opens a share.
- Opening entries for other shares or other profile hashes in the same ledger: ignored for this share.
- An owner-only share given with no `--share`: the run has no share and keeps today's legacy behaviour.
- A key in the key-ring ledger whose label is not among the profile's key labels and that is not removed: the run is
  refused before anything is sent (`budget.profile_key_label`), so a request can never be charged to a key the study did
  not list.
- Profile end time before now: every dispatch refused with `budget.campaign_ended`, as with the compiled end.
- Profile combined cap above the compiled 1000 USD cap: refused (`budget.profile_invalid`, field `combined_cap_usd`);
  a profile can lower the money limits, never raise them above the compiled ones.
- Profile given together with `--spend-file`: refused with usage exit 2, as for today's share runs.
- Profile given without `--share`: refused with usage exit 2 (`usage.share`); a profile always names the share it
  charges, so a profile run never falls back to the legacy unshared spend file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (MG-1079 FR-009): A Qt-free reader MUST accept exactly the `mg.budget_profile/1` shape of MG-1079's
  data-model.md and refuse anything else with `budget.profile_invalid` and the offending field name: unknown or missing
  fields, duplicate keys, a wrong schema, amounts that are not six-decimal-or-shorter USD strings, a combined cap of 0 or
  above the compiled combined cap, share caps that sum above the combined cap, 0 or more than 8 shares, a share cap of 0,
  share names outside 1..32 of `[a-z0-9_-]`, an end time not in `YYYY-MM-DDTHH:MM:SS[.mmm]Z`, a negative opening balance,
  0 or more than 5 key labels (key-ring label rules), a ledger name outside its rule, an album limit outside 1024..32000.
- **FR-002**: The profile's identity MUST be the SHA-256 of the file's bytes as read (lower-case hex).
- **FR-003** (MG-1079 FR-010): A share opening (`mg.share_opening/1`) MUST be one line in the profile ledger with
  `share`, `profile_sha256`, `owner_quote` (1..2000 characters), `quoted_utc` and `recorded_utc`; an owner-only share is
  open only when at least one line names this share and this profile's SHA-256. Any other case is
  `budget.owner_only_share`. No flag and no profile field opens it. The tool only reads the ledger; appending an
  opening is a person's action outside the tool.
- **FR-004**: The profile ledger MUST be the file named by `ledger_name` in the same folder as the key-ring ledger.
- **FR-005**: `real_validation --budget-profile FILE` MUST, for the whole run, take the combined cap, the share cap of
  the selected share, the campaign end, the opening balance and the album-bible limit from the profile instead of the
  compiled constants (combined cap 1000 USD, shares research/engineering, hard stop 2026-12-12 23:59 EST, album limit
  4096), and MUST apply the key ring's hard stop at the profile's end time. The profile's combined cap MUST be compared
  with this profile's own spend (all its share spend files, spent plus reserved, plus the request's worst case,
  `budget.over_combined`); the key ring's compiled combined cap still applies beside it. At and after the profile end the tool refuses with
  `budget.campaign_ended` before the key ring is asked; the key ring's own `keyring.hard_stop` uses the same instant. Share spend MUST be kept in
  `budget-<profile_id>-share-<share>.jsonl` beside the key-ring ledger, and the RC1 share and opening-balance files MUST
  NOT be read or written while a profile is given.
- **FR-006**: With a profile, the selected share MUST be one of the profile's shares (`usage.share` otherwise), and a
  usable key-ring key whose label is not in `key_labels` MUST stop the run with `budget.profile_key_label` before
  anything is reserved or sent.
- **FR-007** (MG-1079 FR-011): With a profile, every dispatch line MUST carry `budget_profile_sha256`; the field MUST be
  listed as an optional dispatch field and in the "Recorded fields" of `docs/guides/privacy-security.md`.
- **FR-008** (MG-1079 FR-012, profile part): The album-bible stage's output limit MUST be the profile's
  `album_bible_max_tokens` when set and 4096 otherwise, and the preflight worst case MUST price that limit.
- **FR-009** (MG-1079 SC-005): Without `--budget-profile`, every output of the tool MUST be byte-identical to the
  predecessor commit's output for the same mock run.
- **FR-010**: The owner quote MUST appear only in the profile ledger: no dispatch, result, preflight, summary, dry-run or
  wire line contains it. The profile SHA-256 appears on dispatch lines (FR-007); the share name appears where it does
  today.
- **FR-011** (MG-1079 FR-013 cases 11, 12, 13, 14, 16, 17): tests MUST be mock and offline (no key, no credential store
  entry, no network, no provider): (11) no profile byte-identical; (12) profile cap and end enforced; (13) owner-only
  share closed, then opened by an entry quoting the owner, refused again for another profile hash; (14) profile SHA-256
  on dispatch lines and absent without a profile; (16) profile album limit used and priced; (17) every malformed-profile
  class of FR-001 refused with its field.

### Key Entities

- **Budget profile** (`mg.budget_profile/1`, MG-1079 data-model.md): one study's money and time limits; identified by
  the SHA-256 of its bytes.
- **Share opening** (`mg.share_opening/1`, MG-1079 data-model.md): one owner decision opening one owner-only share of
  one profile version.
- **Profile ledger**: the append-only file of share openings beside the key-ring ledger.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the malformed-profile classes listed in FR-001 (at least 15 planted files) are refused with
  `budget.profile_invalid` naming the expected field, and a well-formed profile is accepted.
- **SC-002**: mock runs without a profile give byte-identical outputs to the predecessor commit (0 differing bytes).
- **SC-003**: in mock runs with a profile, 0 requests are sent past the profile's combined cap, share cap or end time.
- **SC-004**: an owner-only share is used in 0 runs without a matching opening entry, and in every run with one.
- **SC-005**: 100% of dispatch lines of profile runs carry the profile SHA-256; 0 lines anywhere outside the profile
  ledger contain the owner quote.
- **SC-006**: every test of FR-011 passes with no key, credential store entry or network access.

## Assumptions

- A profile can only tighten the compiled money limits (combined cap at most the compiled 1000 USD); raising a limit
  above the compiled one stays an owner code change.
- Opening an owner-only share is done by a person appending a line to the profile ledger; the tool gives no command to
  write it (an owner decision cannot be authorized by the study file or by the tool's flags).
- The per-share spend files stay beside the key-ring ledger, named from the share name as today.
- The key-ring ledger's per-key caps and rollover rules are unchanged (FR-011a of MG-1079: key-level codes stay
  `keyring.*`).
- MG-1079's folder is not edited beyond the task notes; this spec refers to its FR ids and data model.
