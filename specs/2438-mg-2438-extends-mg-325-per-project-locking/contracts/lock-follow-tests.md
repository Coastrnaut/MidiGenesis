# Contract: MG-2438 tests

| Test | QtTest function | Asserts |
|---|---|---|
| backlog.r8_165.ac01_follower_sees_writer_versions | followerSeesWriterVersions | read-only opener reads sequence s, holder commits, opener reads s+1 with the new note; opener commit refused `ws.service.read_only` |
| backlog.r8_165.ac01_planted_stale_follower_rejected | plantedStaleFollowerRejected | the cached-snapshot view fails the follower oracle; the real opener passes |
| backlog.r8_165.ac03_stale_released_live_holder | staleReleasedLiveHolder | live-holder oracle holds with the stale "released" body; unreadable body case re-checked |
| backlog.r8_165.ac03_planted_trusting_acquire_rejected | plantedTrustingAcquireRejected | the description-trusting acquire claims the lock, the live-holder oracle rejects it |

Product contract unchanged: specs/325-mg-325-per-project-locking/contracts/project-lock.md.
