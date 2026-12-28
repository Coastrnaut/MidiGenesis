# Feature Specification: Tests keep their made-up keys out of the computer's real key store

**Feature Branch**: `feat/mg-4831-tests-off-real-store`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4831: "The ten tests that write made-up keys into the real Windows credential store use an in-memory store, and no
test file calls Windows directly past the guard. At most one small test still shows that the real store works, below
MidiGenesis/test/<random>; it runs only in the gate and in CI. No entry is left behind when a test is killed."

## Background

The computer's key store (on Windows the Credential Manager) holds the person's real Claude keys. MG-4741 made sure that a test run
can use only names below `MidiGenesis/test/` in it. Ten tests still write made-up keys there under such names, and three of their
source files ask Windows directly, so MG-4741's guard doesn't see them. A test that is killed leaves its made-up key in the person's
key store. Because of that, agents may not run these ten tests, and faults in them are found only in the gate.

The ten: `cli.r6_studio_keys`, `cli.r6_studio_keys_redaction`, `cli.r6_studio_keys_import`, `backlog.mg_4535.ac02`, `test_ai_account`,
`test_credentials`, `test_credentials_multikey`, `test_provider_panel`, `test_real_validation_connect` and
`governance.r6_multikey_redaction`. `cli.r6_studio_catalog_sufficiency` starts the same key commands and is treated with them.

What each of the eleven uses instead:

| Test | Store |
|---|---|
| `test_credentials`, `test_credentials_multikey`, `test_ai_account`, `test_provider_panel`, `governance.r6_multikey_redaction` | the program's Windows store over a stand-in for the Windows calls, in memory |
| `test_real_validation_connect` | the store in memory of a practice run |
| `cli.r6_studio_keys`, `cli.r6_studio_keys_redaction`, `cli.r6_studio_keys_import`, `backlog.mg_4535.ac02`, `cli.r6_studio_catalog_sufficiency` | the test key store in the test's own folder |

## Clarifications

### Session 2026-12-25

No one was asked; each answer is a documented default that can be changed later.

- Q: Must a made-up key look different from a real one for the test store? → A: Yes, it starts with `sk-ant-test-`, as the tests' keys
  already do. A rule on the key itself holds even when a person switches the test store on by mistake (FR-004).
- Q: What happens when only a part of the test settings is there? → A: With a valid test name prefix the command is refused. Without
  one the other two settings open no test store; in a test run MG-4741's guard protects the person's keys, and the default store holds
  nothing (FR-003, FR-011, FR-015).
- Q: How is "only in the gate and in CI" recognised? → A: By a mark that the gate sets for its own test steps, and by the mark GitHub
  sets for each job. Both are looked at when the test starts, so a build folder that a gate used before gives no later permission (FR-006).
- Q: Does the clean-up look for entries that killed runs of the old ten tests left earlier? → A: No. It removes only names of the
  one test, of runs that have ended; anything else may belong to someone else (FR-009).
- Q: Which key-ring records may a key command open while a test store is on? → A: Only records inside the test's own folder, and never the
  person's own, however it is named. Anything else would show or change a real record while the warning says that nothing of the person's
  is touched (FR-014, changed after the outside reading).
- Q: Does the test store give the program the clipboard? → A: No. No test may read the person's clipboard; `--key-from clipboard` is
  refused in a test run (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The ten tests never touch the real key store (Priority: P1)

An agent or a developer runs any of the ten tests on a computer that holds the person's keys. Nothing is written to, read from or
deleted in the real key store, whatever happens to the test.

**Why this priority**: it removes the risk to the person's key store and lets agents run these tests again.

**Independent Test**: with a real store that would record every call, run the eleven tests: no call arrives.

**Acceptance Scenarios**:

1. **Given** a computer with a real key store, **When** one of the eleven tests runs, passes, fails or is killed, **Then** no entry
   of any name was written to that store.
2. **Given** a test of the key commands of the real program, **When** it adds, lists, imports and removes made-up keys, **Then**
   they are kept only in a folder of that test, and the test checks the same results as before.
3. **Given** a practice run (`--mock yes`) of the paid-run tool, **When** it stores and removes its key, **Then** it uses a store in memory.
4. **Given** a run marked as a test run, **When** a test creates the computer's default store itself and asks it to save, find or remove a key under a
   test name, **Then** the store holds nothing, saves nothing, and the computer's store gets no question (FR-015).

### User Story 2 - The test key store can never hold a real key (Priority: P1)

The program that people use contains the switch for the test key store, because the tests start that same program. A person's key must
never end up in a plain file through it.

**Why this priority**: a real key in a readable file would be a leak, which is worse than the fault being repaired.

**Independent Test**: switch the test store on and offer a key that is not marked as made up; it is refused and no file holds it.

**Acceptance Scenarios**:

1. **Given** the test store is on, **When** a key without the made-up mark is added or imported, **Then** it is refused with
   `cred.test_keys_only`, no entry is made in the key-ring record, and no file holds any part of the key.
2. **Given** a valid test name prefix without the test-run mark or without a test record, **When** a key command starts, **Then** it is refused with
   `studio.host.no_key_store` and neither the test store nor the real store is used. The one exception is the real-store test of story 3: in a
   test run without a test record it asks for the real Windows store below the test name with a setting of its own (FR-007).
3. **Given** none of the test settings, **When** a person uses the key commands, **Then** everything works as before.
4. **Given** the test store is on, **When** any key command names a record outside the test's folder with `--ledger`, **Then** it is refused with
   `keyring.test_record_only`, the record keeps its bytes, and nothing from it is shown.
5. **Given** the test store is on, **When** the person's own record is named, by `--ledger` or as the test's record, **Then** it is refused in the
   same way, also when it lies inside the test's folder.
6. **Given** the test store is on, **When** `--ledger` names another record inside the test's folder, **Then** it is used.
7. **Given** the test store is on, **When** any key command ends, **Then** its answer has the warning that this is a test key store, with the name of the
   setting to remove (FR-013).

### User Story 3 - One small test still shows that the real Windows stores work (Priority: P2)

The gate and CI still check once, on the real Windows Credential Manager, that the studio's store and the command line's store save,
find, compare and remove a key, and that each answers truly whether something is stored (MG-4683's open task T019).

**Why this priority**: with every other test off the real store, nothing else would notice a fault in the calls to Windows.

**Independent Test**: run it with the gate's mark and without: with it, both stores are checked; without it, it is skipped and starts nothing.

**Acceptance Scenarios**:

1. **Given** the gate or CI on Windows, **When** the suite runs, **Then** `real.windows_credential_store` checks both stores with
   made-up keys below `MidiGenesis/test/real-store/<random>/`, and all of its entries are gone afterwards.
2. **Given** an agent's or a developer's run, **When** the same test is selected in any way, **Then** it is reported as skipped and no
   program is started.
3. **Given** the test was killed or timed out, **When** the suite goes on, **Then** a clean-up step removes what it left; **and given**
   the whole suite was killed, **Then** the next run of the test removes it first.

### User Story 4 - A new test can't bring the fault back (Priority: P2)

Someone writes a new test that asks Windows directly or opens the real store. The suite names the file and fails.

**Why this priority**: the ten tests grew one by one; a rule that nobody checks would be forgotten again.

**Independent Test**: plant such a line in a copy of a test file; the check reports the file and the text of the line.

**Acceptance Scenarios**:

1. **Given** a test source other than the one real-store test, **When** it names a Windows credential call or opens the real Windows
   store, **Then** `build.tests_off_real_store` fails and names the file and the text of the line.

### Edge Cases

- The settings for the test store point at a folder that can't be written: the add fails with a clear code and the record is unchanged.
- A made-up key from an earlier, killed run lies in the test's folder: the test clears its own folder first.
- Two copies of the real-store test run at once on one computer (two gates): each removes only entries whose run has ended.
- An entry below `MidiGenesis/test/real-store/` whose name does not fit the test's own form: it is left alone.
- macOS and Linux: the test store is the same; the real-store test exists only on Windows.
- `--ledger` leads out of the test's folder by `..`, a link or another spelling: the place it really leads to counts.
- `--ledger` names a file that doesn't exist yet: inside the test's folder it is a new record, anywhere else it is refused and not made.
- The folder or the file can't be resolved: refused.
- A test creates the computer's default store itself, or opens a window or service without giving it a store, with a test name: it gets a store
  that holds and saves nothing (FR-015). FR-010's check also names the first of the two.
- A damaged value is planted in the real store for T019: it carries only the word "damaged" and does not outlive the login session.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: None of the eleven tests may write to, read from, list or delete in the computer's real key store. They use a store in
  memory, or one in the test's own folder when they start the real program. What they check otherwise stays.
- **FR-002**: The real program MUST use the test key store only when all three hold: the run is marked as a test run
  (`MG_NO_LIVE_CALLS=1`), a test name prefix is given (below `MidiGenesis/test/`, ending in `/`), and a test record is named. It never offers the
  person's clipboard.
- **FR-003**: With a valid test name prefix but without one of the other two, the key commands MUST be refused with
  `studio.host.no_key_store`; no store is used. The one exception is FR-007.
- **FR-004**: The test key store MUST accept only keys that start with `sk-ant-test-`. Any other key is refused with
  `cred.test_keys_only`, before anything is written. The message MUST NOT contain any part of the key. The same holds for the real
  Windows store when the command line uses it below a test name (FR-007).
- **FR-005**: Practice runs (`--mock yes`) of the paid-run tool MUST use a store in memory; paid runs keep the real store as before.
- **FR-006**: Exactly one test, `real.windows_credential_store`, may use the real Windows store; its clean-up step
  (`real.windows_credential_store_clean`) belongs to it and follows the same rules. It MUST carry the label
  `real_credential_store`, use only names below `MidiGenesis/test/real-store/<process>-<start time>-<random>/` (process and start time tell FR-009 whether
  that run has ended), and run only in the gate and in CI. Selecting it
  anywhere else MUST report it as skipped without starting its program; this MUST be enforced by the build files, whatever preset or
  filter is used.
- **FR-007**: The real program MAY use the real Windows store below a test name only when this test asks for it with a setting of its
  own, which names the test's own folder. That setting MUST have no effect without a valid test name prefix, so it can never lead to the person's keys. The
  test-run mark (`MG_NO_LIVE_CALLS=1`) is needed too: without it, the prefix alone already leads to the refusal of FR-003.
- **FR-008**: The test MUST check, for the studio's store and for the command line's store: save, find, compare, remove, and the answers
  "nothing stored" and "a key is stored"; and that another key for a taken name is refused. For the studio's store also "a damaged value is
  stored", and that Windows takes `k1` and `K1` for one name; for the command line's store also that the stored key is kept after the record was
  lost. This is all that T019 of MG-4683 asks for (its amendment 001 lists it for each store).
- **FR-009**: Entries of a killed run MUST be removed by a clean-up step that runs even when the test was killed or timed out, and
  otherwise by the next run before it starts. Only entries of runs that have ended are removed.
- **FR-010**: A check MUST fail when any other test source names a Windows credential call, creates the Windows store or the computer's
  default store without a stand-in, or names the setting of FR-007. The contract lists the calls and forms that it looks for; "without a
  stand-in" means that the Windows store is created with nothing given to it, or that the default store is asked for.
  The paid-run tool may create the real store in one place, for paid runs only;
  one test (`qt.r7_credential_store`) may create the default store to look at its type, and asks that store nothing;
  the test of FR-015 (`test_mg4741_credential_guard`) may create it over a stand-in.
- **FR-011**: MG-4741's rule, its codes and its refusals MUST stay unchanged.
- **FR-013**: While a test store is in use, every key command MUST say so in a warning, with the name of the setting to remove, so that a
  made-up key can't pass for a real one.
- **FR-014**: While a test store is in use, a key command MUST open only a key-ring record that really lies inside the test's own folder
  (the folder of the test's record, or the folder named by FR-007's setting), and never the person's own record. Any other record is refused
  with `keyring.test_record_only` before it is read; it is neither shown nor changed.
- **FR-015**: In a run marked as a test run, the program's default store MUST be one that holds nothing, saves nothing and never asks the
  computer's store, whatever the name. MG-4741's refusals for the person's names stay the same. On Windows only FR-006's test
  reaches the real store.
- **FR-012**: For a person who uses none of the test settings, every answer, code and message MUST be the same as before
  this feature (integ/rolling at c7e3200f22, apart from what MG-4683 and MG-4756 change on purpose). The key commands' tests over a store in memory
  give none of the settings and keep their expected answers; which store the installed program opens then is read from the code (see below).

### Key Entities

- **Made-up key**: a value that starts with `sk-ant-test-`; no real Claude key does.
- **Test key store**: a folder beside the test's record, one file per made-up key.
- **Test name**: a name below `MidiGenesis/test/` (MG-4741's rule).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On Windows the number of tests that can reach the real key store falls from 11 to 1.
- **SC-002**: 0 test sources outside the one real-store test name a Windows credential call or open the real Windows store.
- **SC-003**: 0 keys without the made-up mark are ever written by the test key store.
- **SC-004**: In a run outside the gate and CI, the real-store test starts 0 programs.
- **SC-005**: After a run of the real-store test, 0 of its entries remain: counted by the test itself at its end, in the gate. For a killed run
  the same is required (FR-009), but it is read from the code and not counted (see "What this feature does not show").
- **SC-007**: With a test store on, 0 of the five key commands that a test runs on a record outside the test's folder, and on a made-up record in the
  person's place, show or change it.
- **SC-008**: In a test run without a given store, 0 questions reach the computer's store for a test name, counted on a stand-in in its place.
- **SC-006**: Each new rule has a planted fault that turns a named test red, without reaching a real store.

## If the test settings are switched on outside a test

The switch is only a set of environment variables; the installed program reads them too. It is not a secret and not a protection
against someone who can already change the person's environment or programs.

**One of the two needed marks alone** (by mistake or on purpose): with only the test name prefix, every key command is refused and says why.
With only `MG_NO_LIVE_CALLS=1`, the person's keys stay closed and no live call is made (MG-4741, MG-3774). Nothing is lost.

**All three settings together** open the test store in the installed program's key commands. Then:

| Question | Answer |
|---|---|
| Can a real key end up in the readable file? | No. A key without the made-up mark is refused before anything is written. This relies on real Claude keys never starting with `sk-ant-test-` |
| Can a real key end up below a test name in Windows? | No. The command line applies the same rule there |
| Can a made-up key look like a real one? | `keys list` shows it as present. Every key command warns that this is a test store and names the setting to remove. A script that ignores warnings does not see it |
| Can the person's own keys be shown, changed or lost? | No. They and their record are not opened, also not with `--ledger` (FR-014). They seem to be gone until the setting is removed; the warning says so |
| Can money be spent on the made-up key? | No. Only the key commands use this store, not the ones that send; and `MG_NO_LIVE_CALLS=1` refuses live calls |
| Does the studio's window use it? | No. It never opens the test key store. With `MG_NO_LIVE_CALLS=1` it shows no stored key and saves or removes none; the person's keys stay where they are |

What remains: someone who controls the person's environment can hide the key list or make the key commands refuse. That person could
also replace the program, so this feature adds no new power. A switch that the installed program does not contain at all would need a
second program that is built only for tests; the tests would then no longer check the program that people get.

## What this feature does not show

- If the whole suite is killed together with its clean-up step (a computer that loses power, a gate that is stopped), an entry can remain until
  the test next runs on that computer. It holds a made-up key.
- Entries that killed runs of the ten tests left on a computer before this feature are not looked for or removed: their names don't say
  whose they are.
- No test starts the installed program's key commands without the test settings: that would open the person's own store. That its choice of the
  person's store is unchanged (FR-012) is read from the code.
- No test kills the real-store test on purpose, or makes the test's folder unwritable. That the clean-up step also runs after a kill is
  CTest's rule for such a step; which entries it removes is read from the code and from a finished run in the gate.
- FR-015 depends on the mark of a test run. The build files set it for every test, and the test runners set it when it is missing. A test program
  started with `MG_NO_LIVE_CALLS=0`, or one that doesn't start through these runners and has no mark, uses the real store when it asks for the default
  one. The check of FR-010 finds such a call in a test source, but not a window opened without a store.
- On Linux `qt.r7_credential_store` still saves, reads and removes one made-up key below `MidiGenesis/test/r7/` in the desktop keyring when one can be
  reached; on macOS only with `MIDIGENESIS_TEST_KEYCHAIN=1`. If it is killed in between, that made-up key stays. The check of FR-010 does not look for
  these two stores.
- The program without a key store (`midigenesis_studio_core`) doesn't read the test settings. `keys list --ledger FILE` shows the labels in that
  file there, as it does without them; it changes nothing.
- The command line's macOS store has no test against the real Keychain (rule of 2026-12-07).

## Assumptions

- MG-4741 (the guard), MG-4756 and MG-4683 are part of the base.
- The gate marks its own runs; CI is recognised by the mark that GitHub sets for every job. Someone who sets the mark by hand asks for
  the real test on purpose; it still uses only test names.
- The studio's window has no switch for the test key store and gets none. Its tests pass it a store; without one it gets the store of FR-015.
