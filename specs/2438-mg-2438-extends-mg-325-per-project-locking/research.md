# Research: MG-2438

## R1 Does a read-only opener see new commits?
- Decision: test it directly with two processes; the expectation is yes (each service read is its own store read). A finding goes to the store read path.
- Alternative: assume it; rejected (AC-1 is exactly this test).

## R2 Writing a stale description
- Decision: the test writes the body itself: CreateFileW in project_lock.cpp opens with FILE_SHARE_WRITE and the lock is one byte at offset 2^40 (kLockOffsetHigh 0x100), so overwriting bytes at offset 0 is allowed while the holder holds the lock; on POSIX the lock is an open-file-description lock on the same far byte and writes are not blocked.
- Alternative: a holder command that rewrites its own body; rejected as unnecessary.

## R3 Planted copies
- Decision: test-local functions only (a cached-snapshot view; a description-trusting acquire), never product flags.

## R4 Test registration
- Decision: QtTest functions run by name: `add_test(NAME backlog.r8_165.ac01_follower_sees_writer_versions COMMAND mg_qt_tests test_lock_follow followerSeesWriterVersions)`, same environment as `test_workspace_lock`.

## R5 Diagnosis wording
- Decision: no change expected: for HeldByOther, project_lock.cpp (~100, ~132) says "The workspace is open in another MidiGenesis session (process N, app version, started T)", built from the body's pid; it never reads the state into the message. The test asserts it.
