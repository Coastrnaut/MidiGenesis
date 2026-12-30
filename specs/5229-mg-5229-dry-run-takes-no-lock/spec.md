# Feature Specification: A dry run takes no run lock and reads no key ring

**Feature Branch**: `feat/mg-5229-dry-run-takes-no-lock`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5229: the dry run of `real_validation` takes the run lock and reads the budget profile and the key ring ledger, so it can hold a live lane's lock. AC-1: a dry run beside a live lane takes no lock and reads no key ring or budget ledger; AC-2: it still prints its plan; AC-3: a planted fault that takes the lock turns the test red.

## What is wrong today

A paid lane holds one lock of the computer for its whole run: only one paid run at a time may use the list of keys. A dry run (`--dry-run yes`) with a real share asks for the same lock. Two things follow:

- Beside a live lane the dry run is refused with exit 3, although it sends nothing.
- A dry run that starts first holds the lock. A paid run that starts in that moment is refused.

The dry run also opens the lane's key ring ledger and the spend files of all shares while the lane writes them.

## Words

- **Dry run**: `--dry-run yes` on `fullsong`, `bench`, `aisong` or `production`. With `--preflight yes` beside it, it is a key check and not a dry run, because the key check reads the key (MG-5239).
- **Real dry run**: a dry run without `--mock yes`. A **practice dry run** has `--mock yes`; its key ring ledger is a file that the person names, never the studio's.
- **Live records**: the studio's key ring ledger and every file beside it: the spend files of all shares, the opening balance and a budget profile's ledger.
- **Run lock**: only one paid run at a time may use the list of keys. **Money lock**: only one program at a time books an amount.

## Clarifications

### Session 2026-12-29

These are the builder's decisions, each reversible, reported to the lead.

- Q: Which dry runs change? → A: Real dry runs with `--share`. Only they touch the live records. A practice dry run takes no lock today and reads only the file named on its command line, so it keeps its full check against the amounts (MG-1127 FR-005, MG-5239 FR-028).
- Q: What does the plan say about the money, when nothing recorded is read? → A: The limits that are fixed (the share's cap, the cap over all shares, the credit gate, the end date) and whether this run alone would pass one of them. It says plainly that what is already spent was not read, and that a real run checks it before its first request.
- Q: May the person still give `--spend-file FILE` to a dry run without a share? → A: Yes, as before. The person names that file, it is only read, and no share or key belongs to it.
- Q: Is the budget profile still read? → A: Yes. `--budget-profile FILE` is a file with limits that the person names. It is no ledger, and a lane doesn't write it. The profile's ledger beside the key ring ledger, which says whether an owner-only share is open, is a live record and isn't read. The plan says that this was not checked.
- Q: What happens to `--spend-records FILE` on a real dry run with a share? → A: The checks of the path stay. No file is written, because its first line holds amounts of the key ring and a dry run has no answer to record.
- Q: What if `--out` names the folder of a run? → A: The dry run stops with exit 2 and writes nothing there. The lock used to keep it out of a live lane's folder; now nothing else would. The plan of an earlier dry run there is replaced as before.
- Q: `production` takes its run allowance and stop line from the money left. What does its plan say? → A: The highest they can be, called "at most", and that they are less when less is left.
- Q: Does a real dry run need to know where the live records are? → A: No. It works too where their folder isn't known.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan the next run while a lane is running (Priority: P1)

The person has a paid lane running and wants to see what the next run would cost at worst.

**Why this priority**: A refused or lost paid run costs money and time; a plan must never cause one.

**Independent Test**: Start each command with `--dry-run yes` and a real share while the run lock can't be had. Each prints its plan.

**Acceptance Scenarios**:

1. **Given** the run lock is taken by a live lane, **When** the person starts a real dry run of `fullsong`, `bench`, `aisong` or `production` with a share, **Then** it prints its plan and ends with exit 0, and it never asked for the run lock or the money lock.
2. **Given** a real dry run is going on, **When** a paid run starts, **Then** the dry run doesn't stand in its way: it holds neither lock.
3. **Given** the live records are damaged or can't be read, **When** a real dry run starts, **Then** its plan and exit code are the same as with good records, because it doesn't open them.

---

### User Story 2 - The plan says what it doesn't know (Priority: P1)

The person must not take "accepted" for "there is enough money left".

**Why this priority**: The dry run used to compare with the recorded amounts. Leaving that out silently would mislead.

**Independent Test**: Read the printed plan and the written plan file of a real dry run with a share.

**Acceptance Scenarios**:

1. **Given** a real dry run with a share, **When** it ends, **Then** the printed plan names the cap and says that what is already spent was not read and that a real run checks it. The written plan holds `recorded_amounts` = `not_read` and no amount as spent, used or left.
2. **Given** a run whose worst case alone is above the cap, **When** the real dry run ends, **Then** the verdict is `refused` with the reason, exit 3.
3. **Given** a practice dry run whose worst case doesn't fit the amounts in its own ledger, **When** it ends, **Then** it is refused as before.

4. **Given** a real dry run of `production` with a share, **When** it ends, **Then** its run allowance, stop line and "the album fits" are given as "at most" or "if enough is left", in print and in the written plan.

### Edge Cases

- `--out` holds a result, a summary, a request log, finished cells or the plan of a real `production` run: exit 2 with the name of the file, and nothing is written.
- `--dry-run yes --preflight yes` with a real share: a key check. It needs a record, takes the run lock and reads the key, as before.
- `--backend cli` with a dry run: nothing is booked, the plan says so as before, and no lock is taken.
- A name that is no share, or `--spend-file` beside `--share`: refused with exit 2 as before, without a look at the live records.
- A share that only the owner opens: the plan is printed and says that it was not checked whether the share is open. The real run still refuses it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A real dry run MUST NOT ask for the run lock or the money lock.
- **FR-002**: A real dry run with a share MUST NOT open, list or look for any live record, and MUST NOT need to know where they are.
- **FR-003**: A real dry run MUST print and write its plan with every cell, its worst case and the run's worst case, with the same worst cases as today.
- **FR-004**: When Claude is paid, the plan of a real dry run with a share MUST say in print and in the written file that what is already spent was not read, and that a real run checks it before its first request. It MUST NOT give a recorded amount or an amount left, also not 0. A limit that
  depends on the amount left MUST be called the highest it can be. An accepting last line MUST say that what is already spent was not checked. For a budget profile it MUST add that it was not checked whether the share is open and whether the keys belong to the profile.
- **FR-005**: The verdict of a real dry run with a share MUST still be `refused` when the run's worst case alone is above the share's cap, the cap over all shares, the credit gate (`fullsong`), the allowance of this run or the profile's cap, or when the end date has passed. This holds for each of the four commands.
- **FR-006**: Real runs, key checks and practice runs, dry or not, MUST keep their locks, checks, texts and exit codes, except that no dry run, also no practice one, adds anything to a result file.
- **FR-007**: A real dry run MUST send nothing and read no key, as before.
- **FR-008**: `--spend-records FILE` on a real dry run with a share MUST keep its checks of the path and write no file.
- **FR-009**: A real dry run with a share MUST NOT write into a folder that holds a run, and MUST NOT change a result that a lane writes there meanwhile.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the run lock not to be had, 4 of 4 dry-run commands print their plan and end with exit 0, and the count of locks asked for is 0.
- **SC-002**: With damaged live records, the written plan is the same as with none, apart from its time.
- **SC-003**: No written plan of a real dry run with a share holds an amount as spent, used or left.
- **SC-004**: A planted fault that takes the lock turns the test of SC-001 red (AC-3).

## Assumptions

- MG-4538 (passed) decides which command lines are dry runs and need no approval. This feature changes nothing there.
- MG-1127 FR-005 says that the dry run reports the credit gate. It still does, and compares it with the run alone. The comparison with the recorded amounts stays for practice dry runs. The same holds for MG-5239 FR-028. The lead names this change in the notes of both.
- Out of scope: what a paid run checks, and the lock of the key list itself.
