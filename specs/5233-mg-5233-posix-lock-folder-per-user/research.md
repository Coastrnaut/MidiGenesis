# Research: MG-5233

## R1 The fixed folder on macOS

- **Decision**: `confstr(_CS_DARWIN_USER_DIR)` plus `midigenesis-locks`, made with mode 0700.
- **Rationale**: The system answers with a folder for this user on this computer and doesn't look at the environment. The manual page of `confstr(3)` says that files in the user's *temporary* folder may be removed after three days without use; it says nothing of the kind about this one. Looked at on the Mac used here (macOS 27.2.1): the folder belongs to the user, mode 0755, so a folder of our own with 0700 is needed for FR-003.
- **Alternatives considered**: `_CS_DARWIN_USER_TEMP_DIR` (a lock held for more than three days could lose its file); the cache folder (emptied at a safe start, which would do, but it says "cache"); the home folder (`HOME` is a setting of the surroundings, and tests change it).

## R2 The fixed folder on Linux and other systems

- **Decision**: `/tmp/midigenesis-locks-<number of the user>`, mode 0700.
- **Rationale**: It exists on every system we build for, it is local to the computer, and the number makes it one folder per user. `/tmp` lets only the owner of an entry remove or rename it, so a checked folder stays ours.
- **Alternatives considered**: `XDG_RUNTIME_DIR` (a setting; missing in scheduled jobs, so two programs could differ); `/run/user/<number>` (only while a login session lasts, and only with systemd); the home folder (may be a network drive shared by several computers).
- **Limit**: another user can make a folder of that name first. Then the lock can't be made and the programs say so (FR-004); they never go on without a lock because of it. Not run here: Linux is tested by linux-ci.

## R3 Respecting an older program

- **Decision**: The program takes the lock file in the fixed folder first and then the one in the old place, always in this order, and holds both.
- **Rationale**: Two new programs meet at the first file. An older program meets a new one at the second. It never takes a second file, so no two programs can wait for each other in a circle.
- **Alternatives considered**: Looking at the old file without holding it (an older program could take it a moment later, so FR-005's second half would fail); the old place only when a file is there (the same gap).

## R4 When the old place can't be used

- **Decision**: `ENOENT`, `ENOTDIR`, `EACCES`, `EPERM`, `EROFS` and `ELOOP` at opening mean that no older program of this user can have a lock there: go on. Every other error, such as too many open files, means "could not be made".
- **Rationale**: An older program would have failed at the same call.
- **Note**: The old file is opened without following a link. An older program follows one. The result is named as a weakness in the spec ("Out of scope").
- **The lock call**: only `EWOULDBLOCK` means that another program holds the file; every other error means "could not be made". The test provokes such an error with `failLockCallForTest`. Opening the file and locking it are both asked again after `EINTR`.

## R5 A program that waits must not give up

- **Decision**: No bound on the tries of a waiting program; 100 as before for one that doesn't wait.
- **Rationale**: The holder removes the file at release, so a waiting program finds that it waited at a file that is gone and tries again. Meanwhile another program can have made the next file. Losing 100 times in a row happens: 8 red runs of 100, then 2 of 60, each with "taken" for a program that waited; 200 of 200 green without the bound. Each lost try means that another program got the lock, so the whole never stands still.
- **Alternatives considered**: Leaving the file where it is (one file per folder and log would stay for good); a pause between the tries (makes it rarer, not impossible).

## R6 Where the code goes

- **Decision**: The class moves out of `src/platform/platform_posix.cpp` into `src/platform/named_lock_posix.cpp`; `named_lock_posix.h` beside it names the folder function and the folder check for the test.
- **Rationale**: MG-5245 changes `platform_posix.cpp` at the same time, and the lead asked for files of their own.
