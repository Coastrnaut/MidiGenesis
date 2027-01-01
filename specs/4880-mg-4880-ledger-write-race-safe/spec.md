# Feature Specification: A ledger write made by another writer is never lost

**Feature Branch**: `feat/mg-4780-4798-group` (ledger id MG-4880)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4880 (value 2, found with MG-4683): "The ledger tool never loses a write made between its last hash check
and the replacement by a writer that doesn't take the lock (tools/ledger/ledger.cpp)."

## Background (facts at 5403759da5)

- `mg_ledger` takes a named lock, checks that the ledger on disk has the hash it loaded (or the hash named in
  `MG_LEDGER_EXPECT_SHA256`), writes the new ledger beside it and replaces the ledger with it
  (`tools/ledger/ledger.cpp:225-239, 276-305`).
- The last check runs inside the replace helper. On Windows it holds the old file open for reading during the check and
  closes it before the replacement (`src/platform/platform_windows.cpp:486-507`); on Linux and macOS nothing guards the
  gap (`src/platform/platform_posix.cpp:46-50`). A writer that does not take the lock (an editor, a script, another
  tool) can change or replace the ledger after the last check; the replacement then throws its write away silently.
- The existing test switch `MG_LEDGER_TEST_RACE_FROM` (with `MG_LEDGER_TEST_FAULT=late-race`) plants a writer only before
  the last check, which the check already catches. Test switches work only on a test copy (a file `mg_ledger_test_copy`
  beside the ledger).

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: On a refusal, is this run's new ledger kept in a file? → A: No. It was made from a ledger that is no longer current; its temporary file is removed and the caller reloads and retries (as for today's stale refusal). The message names the other writer's file and any set-aside file.
- Q: What does the next save do when a set-aside file of a stopped save lies beside the ledger? → A: It refuses and names that file; no automatic repair (FR-005).
- Q: Is the order change needed on Linux and macOS too? → A: Yes, the same steps on every platform; only Windows can also hold the set-aside file without write sharing, the limit on the others is named.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A late write by another program survives (Priority: P1)

Someone edits the ledger with another program while `mg_ledger` saves. Whatever happens, the other program's bytes are
either still the ledger, or kept in a named file, and `mg_ledger` says its own save was refused.

**Why this priority**: the ledger owns open work and acceptance; a lost write loses records without anyone noticing.

**Independent Test**: on a test copy, plant a writer that replaces the ledger after the last check; check the file's
bytes, the files beside it and the message.

**Acceptance Scenarios**:

1. **Given** a test copy and a planted writer that puts other bytes under the ledger's name after the last check,
   **When** `mg_ledger set ...` saves, **Then** it exits non-zero, the ledger holds exactly the other writer's bytes, the
   message says the save was refused because the ledger changed and names the set-aside old ledger that stays beside
   it, and this run's temporary file is removed.
2. **Given** a planted writer that changes the ledger after the hash was read but before it is moved aside, **When**
   the save runs, **Then** it is refused as a stale ledger and the other writer's bytes are the ledger (as today).
3. **Given** no other writer, **When** the save runs, **Then** the result and the ledger bytes are the same as today and no
   other file is left beside the ledger.
4. **Given** the old ledger cannot be put back under its name after a refusal (a file has that name meanwhile),
   **When** the save is refused, **Then** both files stay, and the message names both.
5. **Given** a save killed between moving the old ledger aside and placing the new one, **When** any command then reads
   the ledger, **Then** the whole old ledger is under the set-aside name, the reader says "a save was stopped; the
   ledger is kept as ..." and names the step that puts it back (rename that file to the ledger's name), never treating
   the ledger as missing, empty or new; after that step the ledger reads as before (lead condition, 2026-12-25).

### Edge Cases

- The ledger is missing at the save (first write): created as today, never replacing a file that appears meanwhile.
- The moved-aside file is held open by another program (Windows): the save retries as today for about two seconds,
  then is refused and the ledger is put back.
- A crash between moving the old ledger aside and putting the new one in place: the old ledger stays under its own name
  beside the ledger's place; the next run refuses to save and names it (no silent repair).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A save MUST put its new ledger in place only when the file it replaces is, at that moment, the file whose
  bytes passed the hash check; it MUST never replace a file that got the ledger's name after the check.
- **FR-002**: When the check fails or another file took the ledger's name, the save MUST be refused (non-zero exit,
  `stale ledger` message naming the files) and every byte written by the other writer MUST still be on disk.
- **FR-003**: After a refusal the ledger's name MUST hold either the other writer's file or the unchanged old ledger;
  a file that cannot be put back MUST be named.
- **FR-004**: A save with no other writer MUST give the same ledger bytes and output as today and leave no extra file.
- **FR-005**: A file left beside the ledger by a stopped save MUST make the next save refuse and name it.
- **FR-006**: Tests run only on a test copy; a test switch plants the late writer after the last check; a plant that
  restores today's order (check, then replace) turns the test red.
- **FR-007**: A reader that finds no ledger but a set-aside one MUST first read again for about two seconds (a save may
  be running) and then refuse, saying a save was stopped, naming the set-aside file and the step that puts it back; it
  MUST never treat the ledger as missing, empty or new (lead condition, 2026-12-25, accepting the empty-name moment as
  a reversible decision).

### Key Entities

- **Ledger file**: `.autonomy/ledger.json` or a test copy.
- **Set-aside file**: the old ledger under a name of its own during the save.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of planted late writes, the other writer's bytes are on disk after the save.
- **SC-002**: Saves without another writer are byte-identical to today's.
- **SC-003**: After a save killed between its two steps, 100% of the old ledger's bytes are under the set-aside name and
  the named step restores them.

## Assumptions

- Cooperating writers keep using the named lock; this feature guards against writers that do not.
- A writer that keeps the ledger open and writes into it in place on Linux or macOS cannot be excluded there; the change
  still never replaces a file that appeared after the check, and the limit is named in the plan.
- The real ledger is never used by tests; tests copy it into their own folder first.
- Between moving the old ledger aside and placing the new one the ledger's name is empty for a moment: a reader that
  takes no lock can find no ledger there and should retry; a crash in that moment leaves the old ledger only under its
  set-aside name (Edge Cases). Only the ledger itself takes the new steps; the plan files the ledger tool writes keep
  today's check-then-replace (their crash test requires the plan whole after a crash in the check).
