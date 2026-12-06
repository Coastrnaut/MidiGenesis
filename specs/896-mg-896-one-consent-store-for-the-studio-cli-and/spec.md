# Feature Specification: One consent store for the studio CLI and the studio window

**Feature Branch**: `feat/mg-896-consent-store` (slot 2)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-896 (engineering amendment followups1206b; item 2 of MG-893, split under cycle-time rule 7, first named
MG-893b). Today the studio CLI keeps provider consent as rows in the song's view preferences (scopes `mock` and
`replay`) and the studio window keeps it in its own consent settings (session grants in memory, persistent grants per
provider, destination and model). The MG-732 parity report (docs/lab/reference/cli/parity-report.md) lists `consent
record`, `consent show` and two consent dialogs as divergent. One store becomes the store of record for both routes,
with no consent lost on migration and none granted silently.

## Clarifications

### Session 2026-12-06

Autonomous run: every answer is a reversible lead decision (CLAUDE.md "never stop a run to ask"), the conservative
option where a security rule is involved.

- Q: Should the one store be the per-user consent file or the song workspace? → A: The per-user consent file (lead
  decision). Consent is a decision of the person, not part of the musical work; a song copied, archived or shared must
  not carry consent to another person. Song binding keeps CLI grants as narrow as before. A song grant is bound to the song's project id and to a random
  per-song consent anchor (a non-secret token kept in the song's view preferences, made at the first grant or import),
  because pinned runs (`--seed` with `--clock`) mint the same project id again; a new song with a reused id therefore
  never inherits an older song's grant.
- Q: When the store file is damaged, does a legacy song row or settings key still count as consent? → A: No (lead
  decision, fail closed): a damaged store yields no grant for any read; legacy locations are read only by the import,
  never as a second source of consent.
- Q: What happens when a read needs to import a legacy row but cannot write the store (lock busy, store unwritable)? →
  A: The read fails closed for that call (no grant) and the import is retried on the next read (lead decision); a read
  that needs no import never takes the lock. `--dry-run` never imports. A song opened in memory (`--input`) keeps its
  anchor for that command only, so a grant recorded on it does not carry to a later command, as before.
- Q: What actor and time does an imported studio-window grant get, since the legacy settings key holds no time? → A:
  actor `studio`, `recorded_at` the import time, `source` `imported` (lead decision); an imported CLI row keeps its
  original actor and time with `source` `imported`.
- Q: Does a revoke of a provider grant also remove it from the legacy settings? → A: Yes; revoke and revoke-all remove
  the grant from the store and the matching legacy settings key, and keep the import marker (lead decision), so neither
  this build nor an older build honours a revoked grant.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Consent recorded by one route is read by the other (Priority: P1)

A person records consent in the studio window (for a remote provider) or with `studio consent record` (for the mock or
replay provider of a song). Whichever route checks consent next sees the same answer, because both read one store.

**Why this priority**: consent is a security rule; two stores that can disagree are the defect this feature removes.

**Independent Test**: `cli.r6_consent_single_store` records a grant through the CLI entry point and reads it through
the studio window's consent store, and records a persistent grant through the studio window's consent store and reads
it with `studio consent show --json`.

**Acceptance Scenarios**:

1. **Given** a song with no consent, **When** `studio consent record --scope mock --i-agree` runs on it, **Then** the
   studio window's consent store reports a grant for scope `mock` of that song, and `studio consent show` reports
   `recorded: true` for `mock`.
2. **Given** a persistent grant recorded in the studio window for provider P, destination D and model M, **When**
   `studio consent show --json` runs on any song, **Then** the output lists that provider grant (provider, destination,
   model, actor, time) and nothing else from it.
3. **Given** a session-only grant in the studio window, **When** the CLI reads the store, **Then** the session grant is
   not listed (session grants stay in the memory of the window that made them).

---

### User Story 2 - Existing consent survives the move to one store (Priority: P1)

A person who recorded consent before this change (CLI rows in a song, studio-window grants in its settings) keeps
exactly those grants after upgrading, and nothing more.

**Why this priority**: losing consent breaks working setups; inventing consent breaks the security rule.

**Independent Test**: `cli.r6_consent_single_store` plants a song with a version 1 CLI consent row and a settings file
with a legacy studio-window grant, opens both through the new store and checks each grant is present exactly once;
a planted damaged row and a planted song without rows produce no grant.

**Acceptance Scenarios**:

1. **Given** a song whose view preferences hold a valid version 1 consent row for `replay`, **When** the CLI or the
   studio window reads consent for that song, **Then** the store holds a `replay` grant for that song with the row's
   original actor and time, and the song row is still present.
2. **Given** a studio-window settings file with a legacy persistent grant, **When** the studio window starts, **Then**
   the store holds the same provider grant and the legacy key is still present.
3. **Given** a song with a damaged consent row (bad format, missing `--i-agree`), **When** consent is read, **Then** no
   grant is recorded for it (fail closed) and the row is left untouched.
4. **Given** a migrated grant that was later revoked, **When** consent is read again, **Then** the legacy row or key is
   not imported a second time (the grant stays revoked).

---

### User Story 3 - A grant never covers more than what was agreed (Priority: P2)

A grant for the mock provider of one song does not cover another song, and a grant for one provider, destination and
model does not cover a different one.

**Why this priority**: the store becomes per-user; without song binding a CLI grant would widen silently.

**Independent Test**: `cli.r6_consent_single_store` records `mock` consent on song A and checks that song B still
refuses `studio provider send --provider mock` with `studio.consent.required`.

**Acceptance Scenarios**:

1. **Given** consent for `mock` on song A, **When** song B (another project id, or the same id minted again by a
   pinned run) sends through the mock provider,
   **Then** the send is refused with `studio.consent.required` and no budget is reserved.
2. **Given** a persistent grant for model M, **When** the window checks model M2 at the same destination, **Then** no
   grant is found.

---

### User Story 4 - Both routes go through one documented entry point (Priority: P3)

Maintainers see `consent record` and `consent show` as seam commands in the parity report: the CLI and the studio
window reach the same record and read entry points.

**Why this priority**: keeps the parity report honest and guards against a second store returning.

**Independent Test**: `governance.r6_cli_parity` passes with `consent record` and `consent show` mapped as seams and
the two consent dialogs naming the seam command.

**Acceptance Scenarios**:

1. **Given** the parity map, **When** the parity check scans the CLI and GUI files, **Then** both routes contain the
   shared entry point calls and the report lists the two commands under the seam section.

### Edge Cases

- The store file is damaged (not JSON, wrong schema): every read fails closed (no grant), the CLI reports
  `studio.consent.store_damaged` on record, and the damaged file is kept as it is (record refuses, so no grant is
  lost by an overwrite).
- The store directory does not exist: it is created on the first record; a read finds no grant.
- Two CLI processes record consent at the same time: both grants are present afterwards.
- The lock cannot be taken within the bounded wait: the record fails with `studio.consent.store_busy` and nothing is
  written; a read that needs no import never takes the lock, and a read whose import cannot take it fails closed for
  that call (no grant).
- `--dry-run` record: nothing is written to the store and no legacy row is imported.
- The song has no project identity (should not happen for a valid workspace): song-scoped consent is refused.
- The studio window's revoke-all clears every grant in the store, both provider and song grants, and keeps the import
  markers, so no legacy row comes back.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One per-user consent store MUST be the store of record for consent recorded through the studio CLI and
  the studio window.
- **FR-002**: The store MUST hold two kinds of grant: song grants (scope `mock` or `replay`, bound to one song's project
  id and consent anchor) and provider grants (provider, destination, model; user-wide). A song grant MUST NOT be returned for any other
  project id; a provider grant MUST NOT be returned for any other provider, destination or model.
- **FR-003**: `studio consent record` and `studio consent show` MUST record and read through the same store entry
  points the studio window uses; `studio provider send` and `studio provider show` MUST read song consent from the
  store.
- **FR-004**: `studio consent show --json` MUST keep its `consents` array (scopes `mock` and `replay`, unchanged keys)
  and add `provider_grants`: every persistent provider grant in the store (provider, destination, model, actor,
  recorded_at), sorted by provider, destination, model.
- **FR-005**: The studio window's persistent grant, revoke and revoke-all MUST write the store (revoke-all also removes
  every legacy settings key); session grants MUST stay
  in memory only and MUST NOT be written to the store.
- **FR-006**: A valid version 1 consent row in a song MUST be imported once into the store as a song grant with its
  original actor and time, the first time either route reads consent for that song; the row MUST NOT be deleted.
- **FR-007**: A legacy studio-window persistent grant in the settings MUST be imported once into the store as a provider
  grant (actor `studio`, time of import) when the window's consent store is created; the legacy key MUST NOT be deleted by the import, and MUST be
  removed when that grant is revoked.
- **FR-008**: Each import MUST leave an import marker in the store; a legacy row or key with a marker MUST NOT be
  imported again, so a revoked grant stays revoked.
- **FR-009**: A damaged legacy row, a damaged store file or a record with an unknown format MUST yield no grant (fail
  closed); with a damaged store no legacy location is read as consent. The store file is damaged when it is not JSON or
  its `schema` is not `mg.consent.store/1`; a single grant with a missing or invalid field is ignored; a legacy row is
  damaged when its format is not `mg.studio.consent` or its flag is not `--i-agree`. Recording into a damaged store MUST be refused (`studio.consent.store_damaged`) without overwriting it.
- **FR-010**: Nothing MUST grant consent without an explicit act: only `--i-agree` on the CLI or the consent dialog in
  the window records a grant; a song without recorded consent MUST stay without it.
- **FR-011**: The store MUST hold no credentials, keys, secrets or prompt text: only scope, project id or provider,
  destination, model, actor and time.
- **FR-012**: The store MUST NOT be written inside a song workspace or a portable archive; the only consent-related
  value in a song is the non-secret consent anchor.
- **FR-013**: The store location MUST be `consent-store.json` beside an explicit settings file of the studio window
  when one is given, else the `MIDIGENESIS_CONSENT_STORE` environment variable when set, else the per-user application
  data folder (`MidiGenesis/consent-store.json`). The studio CLI has no settings file, so it uses the variable or the
  per-user default, the same file as a studio window started without an explicit settings file.
- **FR-014**: Writes MUST be atomic (write a temporary file, then replace) and serialised by a lock file with a bounded
  wait of at most 5 seconds (a lock file older than 60 seconds is stale and removed, so a killed writer cannot block
  consent), so concurrent recorders cannot lose a grant.
- **FR-015**: The offline default, the cloud consent dialog, no silent provider switch and no automatic resend MUST
  stay unchanged; the store module MUST be part of the Qt-free, network-free core.
- **FR-016**: The parity map MUST mark `consent record` and `consent show` as seam commands naming the shared entry
  points, and the two consent dialogs MUST name the seam command; the parity report, CLI reference and action audit
  goldens MUST be regenerated through their update paths.
- **FR-017**: Existing CLI outputs of other commands MUST stay byte-identical; existing consent tests of the window
  MUST pass against the shared store.

### Key Entities

- **Consent store**: one per-user file (`mg.consent.store/1`): a list of grants and a list of import markers.
- **Song grant**: kind `song`, project id, consent anchor, scope (`mock`|`replay`), actor (`cli`|`studio`), recorded_at (UTC), source
  (`recorded`|`imported`).
- **Provider grant**: kind `provider`, provider, destination, model, actor, recorded_at, source.
- **Consent anchor**: a random token per song (view preference `studio.consent`/`anchor`), not consent and not a
  secret; made on the first grant or import of that song, never by a dry run.
- **Import marker**: which legacy item was imported (`song:<project id>:<scope>:<first 16 hex of the sha256 of the version 1 row text>` or `settings:<legacy key hash>`) and
  when.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Consent recorded through either route is read by the other in 2 of 2 directions.
- **SC-002**: 100% of valid legacy grants in the two planted legacy locations (CLI song row, window settings key) are
  present after migration; 0 grants appear for a planted song without consent or with a damaged row.
- **SC-003**: A grant for song A is honoured for 0 other songs; a revoked migrated grant comes back 0 times.
- **SC-004**: 0 parity rows for consent remain divergent; `governance.r6_cli_parity` passes.
- **SC-005**: Two concurrent CLI recorders on two songs leave 2 of 2 grants in the store.

SC-001, SC-002, SC-003 and SC-005 are measured by `cli.r6_consent_single_store`; SC-004 by `governance.r6_cli_parity`.

## Assumptions

- The studio window has no song-grant user interface in this feature; it reads song grants through the store API (the
  window does not use the mock or replay provider classes of the CLI).
- A revoke command for the CLI is out of scope; revocation stays in the studio window (revoke and revoke-all).
- The test suite gives every test its own store file through `MIDIGENESIS_CONSENT_STORE`, so tests never touch the
  person's real store.
- A lock wait of at most 5 seconds is enough for a person's machine; a busy lock fails the record instead of waiting.
