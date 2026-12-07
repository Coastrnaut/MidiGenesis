# Tasks: Linux Qt services (MG-990)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/linux-services.md
**Tests**: requested (FR-009): `qt.r7_linux_services`.

## Phase 1: Setup

- [X] T001 Register `qt.r7_linux_services` (program test_r7_linux_services in mg_qt_tests, links mg_qtsupport and mg_workspace_qt) in tests/r7/linux_qt/linux_qt.cmake
- [X] T002 Link `${CMAKE_DL_LIBS}` into mg_qtsupport on UNIX in src/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Add include/midigenesis/qt/native_library.h and src/qt/native_library.cpp: LibraryFormat {WindowsX64, LinuxX64}, kHostLibraryFormat, hasLibraryFileName (".dll"; ".so" or ".so.<digits>[.<digits>...]"), libraryImageProblem (PE "MZ"/"PE\0\0"/machine 0x8664; ELF "\x7fELF", class 2, data 1, e_type 3, e_machine 62; empty string when ok); POSIX-only openLibrary (dlopen RTLD_NOW|RTLD_LOCAL, dlerror text), librarySymbol, closeLibrary

## Phase 3: User Story 1 - one writer per workspace on Linux (P1)

- [X] T004 [US1] Factor the diagnosis text (held by another, acquired variants, probe messages, the self holder) into shared helpers in src/workspace_qt/project_lock.cpp, keeping every Windows string and code identical
- [X] T005 [US1] POSIX branch in src/workspace_qt/project_lock.cpp: Handle{int fd}; tryAcquire (open O_RDWR|O_CREAT|O_CLOEXEC 0644, F_OFD_SETLK F_WRLCK on byte 2^40 len 1; EAGAIN/EACCES = held by another), description via pread (max 4096) and pwrite+ftruncate+fsync, release (write released, F_UNLCK, close), probeLock (O_RDONLY, ENOENT = no session, F_OFD_SETLK F_RDLCK then F_UNLCK), errors `ws.lock.io` with strerror text
- [X] T006 [US1] Lock cases in tests/r7/linux_qt/test_r7_linux_services.cpp: acquire, second acquire in the same process held by another with holder described, probe held without changing the lock file bytes or time, release then acquire reports normal close, a "held" description without a holder reports a crashed previous session, missing directory `ws.lock.dir` (both platforms)

## Phase 4: User Story 2 - loaders refuse without crashing (P1)

- [X] T007 [US2] src/qt/fluidsynth_loader.cpp: include windows.h only on Windows; Linux branch of load() and the destructor per the contract (absolute, name, ELF check, dlopen, dlsym, fluid_set_log_function); Windows branch unchanged
- [X] T008 [US2] src/qt/projectm_library.cpp: Linux branch of load(), destructor (dlclose) and initGlew ("not_loaded") per the contract; Windows branch unchanged
- [X] T009 [US2] Loader cases in tests/r7/linux_qt/test_r7_linux_services.cpp: library-name and image checks on hand-built PE and ELF headers (both formats, every platform); missing, relative, text-file and other-platform-image paths give the contract codes on the host platform

## Phase 5: User Story 3 - honest refusals (P2)

- [X] T010 [US3] Refusal cases in tests/r7/linux_qt/test_r7_linux_services.cpp: Linux sandbox `sandbox.unavailable` and native MIDI apiName "none", no devices, open fails `midi.device_missing`; Windows native apiName "WinMM" (no device opened)

## Phase 6: Polish

- [X] T011 Build through the token and run qt.r7_linux_services plus the existing lock, FluidSynth, projectM, sandbox and MIDI device tests
- [ ] T012 Full Release ctest after the final `git merge main` (group step)

## Dependencies

T003 before T007-T009; T004 before T005; T001 before the test tasks. US1 and US2 are independent (different files).

## Parallel opportunities

T004/T005 (project_lock.cpp) parallel with T007/T008 (loader files).

## Implementation strategy

MVP = US1 (lock). Then US2, then the US3 refusal checks.
