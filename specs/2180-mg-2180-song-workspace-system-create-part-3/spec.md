# Feature Specification: Tiered thinning of scheduled song backups

**Feature Branch**: `feat/g008-workspace`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-2180 (ledger AC-4): "Backup thinning keeps the expected backups in each retention tier and never removes the
only backup holding a version id. Test backlog.cap_0542c.ac01_thin_backup_retention_tiers [fail: Thinning removes a backup
that is the only holder of a version id.]"

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: May the space-limit rule still remove a backup that its tier keeps? → A: Yes, as today: after thinning, the space
  rule removes the oldest staying scheduled backups first, never the newest and never a unique holder.
- Q: Is the age of a backup measured from the planning time or from the newest backup? → A: From the planning time (the
  scheduler's tick time), so a song left closed for a month thins by calendar age when it reopens.
- Q: Are tiers saved with the song or offered in the studio or command line? → A: No. They are a scheduler policy value
  set by the host; the studio and command line keep the keep-count setting (no stored format change).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recent backups dense, older ones sparse (Priority: P1)

A musician leaves scheduled backups on for weeks. Today the song keeps only the newest N scheduled backups, so either the
folder grows (large N) or older history disappears early (small N). With retention tiers the song keeps every scheduled
backup from the last hours, one per day for the last days and one per week for the last weeks, and thins the rest.

**Why this priority**: it is the capability the acceptance names; it gives long reach back in time for little space.

**Independent Test**: plan a rotation over a fixed list of scheduled backups spread over several weeks with tiers
"every backup for 24 hours, one per day for 7 days, one per week for 4 weeks" and compare the kept set with the expected
one, backup by backup.

**Acceptance Scenarios**:

1. **Given** hourly scheduled backups over the last 24 hours and tiers whose first tier keeps everything for 24 hours,
   **When** the rotation is planned, **Then** none of those backups is removed.
2. **Given** several scheduled backups on each of the last 7 days (older than 24 hours) and a daily tier of 7 days, **When**
   the rotation is planned, **Then** exactly the newest backup of each day is kept and the others are removed.
3. **Given** daily backups across the last 4 weeks (older than 7 days) and a weekly tier of 4 weeks, **When** the rotation
   is planned, **Then** exactly the newest backup of each week is kept and the others are removed.
4. **Given** scheduled backups older than the last tier, **When** the rotation is planned, **Then** they are removed.

---

### User Story 2 - Thinning never loses a version (Priority: P1)

A version of the song exists only in one old backup (the live song and every other backup no longer hold it). Thinning
would remove that backup by its tier, but it must stay.

**Why this priority**: the acceptance's failure case; unique history is never silently deleted (autocreator.md section 5).

**Independent Test**: the same planner call with one backup that a tier would drop holding the only copy of a version id.

**Acceptance Scenarios**:

1. **Given** a backup that its tier would remove and that is the only holder of a version id, **When** the rotation is
   planned, **Then** it is kept and counted as kept because it is unique.
2. **Given** two backups in one tier bucket that each hold a version id found nowhere else, **When** the rotation is
   planned, **Then** both stay.

---

### User Story 3 - Nothing changes for songs without tiers (Priority: P2)

A song whose backup policy has no tiers keeps the existing rule (newest N scheduled backups, then the space limit).

**Why this priority**: existing songs and settings keep working unchanged.

**Independent Test**: the existing rotation checks pass unchanged, and a policy with no tiers plans the same removals as
before.

**Acceptance Scenarios**:

1. **Given** a policy without tiers, **When** the rotation is planned, **Then** the removals equal the keep-count rule.

### Edge Cases

- Manual, named and unreadable backups are never thinned, in any tier.
- The newest scheduled backup is always kept, whatever the tiers say.
- Two backups with the same creation time in one bucket: the one whose folder name sorts last is the newest.
- A backup dated in the future (clock moved back) counts as age 0, in the first tier.
- The space limit still applies after thinning (oldest staying scheduled backups first, unique holders kept).
- Invalid tiers (a window that does not grow from tier to tier, a spacing that is 0, larger than its window, or more than
  8 tiers) are refused when the policy is set, with the existing policy error code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The backup policy MUST accept an optional ordered list of retention tiers (at most 8). Each tier has a window
  (how far back it reaches, in hours, measured from the planning time) and a spacing (in hours): within the tier at most
  one scheduled backup is kept per spacing interval. A spacing equal to 1 hour or smaller than the backup interval keeps
  every backup in practice.
- **FR-002**: Tier windows MUST strictly increase from tier to tier; each window MUST be 1..87600 hours (10 years); each spacing
  MUST be at least 1 hour and at most its window; at most 8 tiers. Other values MUST be refused with `ws.backup.policy`.
- **FR-003**: A scheduled backup belongs to the first tier whose window covers its age. Within that tier, backups are
  grouped by the spacing interval of their creation time (whole intervals counted from the Unix epoch, UTC); the newest
  backup of each group is kept and the others become thinning candidates. Scheduled backups older than the last window
  are all thinning candidates.
- **FR-004**: A thinning candidate MUST be removed only when every version id it holds is in the live song or in a backup
  that stays; otherwise it is kept and counted in the plan's "kept because unique" count.
- **FR-005**: The newest scheduled backup MUST always be kept. Manual, named and unreadable backups MUST never be removed
  by thinning.
- **FR-006**: When tiers are configured they replace the keep-count rule; the space limit rule still runs afterwards,
  unchanged. When no tiers are configured, the plan MUST be identical to the existing keep-count plan.
- **FR-007**: Planning MUST stay pure (no file access) and deterministic: the same backups, policy and planning time give
  the same plan, with removals listed oldest first.
- **FR-008**: The scheduler MUST pass its tick time as the planning time, so tier ages are measured from that tick.

### Key Entities

- **Retention tier**: a window (hours back from now) and a spacing (hours); at most one scheduled backup per spacing
  interval stays inside the window.
- **Thinning candidate**: a scheduled backup a tier would drop; removable only when it holds no unique version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixed fixture (hourly backups for the last 24 hours, three a day for days 2-7, one a day for days
  8-35, one a day for days 36-40; tiers 24 h/1 h, 168 h/24 h, 840 h/168 h), the kept set equals the set computed by the
  test's independent oracle from FR-003 exactly, every backup compared, and nothing older than 840 hours stays unless it
  holds a unique version.
- **SC-002**: In every fixture case, 0 backups that are the only holder of a version id are removed.
- **SC-003**: With no tiers, 100% of the existing rotation checks pass unchanged.
- **SC-004**: Test `backlog.cap_0542c.ac01_thin_backup_retention_tiers` passes and fails when the uniqueness guard is
  removed (planted fault).

## Assumptions

- Tiers are a setting of the planner and the scheduler policy; showing or editing them in the studio window is not part of
  this feature (the studio keeps its current keep-count setting, so its behaviour is unchanged).
- "Day" and "week" are fixed 24-hour and 168-hour intervals in UTC; local calendars and daylight saving are not used.
- Only scheduled backups are thinned, as in the existing rotation (MG-348).
- Qt-free core code; no network, no new library.
