# Contract: the named process lock off Windows

The public class `NamedProcessLock` (include/midigenesis/core/platform.h) keeps its functions and their meaning. Only its comment about the place of the file changes.

| Call | Result | When |
|---|---|---|
| `acquire(false)` | false, `createFailed()` false | another program holds the lock in the lock folder or in the old place |
| `acquire(false)` | false, `createFailed()` true | the lock folder can't be used (FR-004), or the system refuses a file for another reason than those of research R4, or refuses a lock without anybody holding it |
| `acquire(true)` | waits | for both files, the lock folder's first, without a bound on the number of tries |
| `acquire(...)` | true | both files are held, or the first one while no older program can use the old place |
| destructor | - | both files are removed and free |

Inside the platform part, for the test (src/platform/named_lock_posix.h):

- `lockFolder()`: the path of the lock folder; empty when the system names none. It reads no environment.
- `failLockCallForTest(error, skip)`, `failOpenForTest(error, skip)`: let one later lock call or one opening of a lock file in the test's own process fail. The program never calls them.
- `useLockFolderForTest(path)`: lets the test put the locks of its own process into a folder that can't be trusted. The program never calls it.
- `makeLockFolder(path)`: makes the folder when it is missing; true only when it is a real folder of this user that nobody else may use.
