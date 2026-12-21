// mg_job_run: run one command so that stopping it also ends every process the command started (chore C6).
//
//   mg_job_run <command> [args...]
//
// The exit code is the command's. cmake/build_token.cmake starts agent builds and tests through it.
//
// Why: agents run `cmd /c "start /belownormal /wait /b ctest ..."` through the token wrapper. A process started with
// `start /b` ignores Ctrl+C, and CMake's own job object lets grandchildren break away, so when `timeout` or a stopped
// agent ended the wrapper, cmd went away and the ctest (or cmake) it started kept running; the orphan then collided
// with the next run (governance.r6_premerge_freshness and r6_journal_kill_points failed beside an orphan).
//
// Windows: the command runs, suspended until assigned, in a new job object with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE and
// no breakaway. A nested job that allows silent breakaway (CMake's, CTest's) stops at this job, so the whole tree stays
// inside it. Three ways out, none leaves an orphan:
//   - the runner is killed: its job handle closes and the system ends the tree;
//   - a console control event (Ctrl+C, Ctrl+Break, close; what `timeout` and an interrupted shell send) reaches the
//     runner: it ends the whole job at once;
//   - the command's own process ends: every process still in the job is ended, except the shared compiler servers
//     the build starts on purpose and other slots may be using (sccache.exe, mspdbsrv.exe) and console hosts
//     (conhost.exe); then the kill limit is cleared so those live on as they would without the runner.
//
// Console hosts (chore C23): sccache starts its server with a new hidden console of its own, and that console's host
// (conhost.exe) is created in the job beside the server. Ending it left the server attached to a dead console, so
// every cl.exe it started from then on inherited that console and failed during loader init with 0xC0000142
// (STATUS_DLL_INIT_FAILED): 629 failed compiles on 2026-12-06 for the server a build had started, while a server the
// lead started from a shell outside any runner kept working. A console host ends by itself once no process uses its
// console, so it is never ended here.
//
// Shared sccache server (chore C23): before the job exists, when SCCACHE_DIR is set (cmake/msvc_env.cmake sets it)
// and sccache.exe is on PATH, the runner runs `sccache --start-server` with SCCACHE_IDLE_TIMEOUT=0, no inherited
// handles and its own hidden console, breaking away from any job that allows it. A server already listening makes it
// exit at once (about 0.1 s); otherwise the shared server starts outside this job, so neither the end of this command
// nor killing the runner can take it down, and it no longer exits after sccache's default 600 s idle timeout, which
// made the next build start a server inside its own job. MG_JOB_RUN_SCCACHE=0 turns this off (governance tests).
//
// Error mode: the runner sets SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX first, and the
// command and its whole tree inherit it, so a test that fails to start under load (0xC0000142) ends with its status
// instead of a modal dialog that waits for a click (owner rule: fixed in code, never in Windows settings).
//
// Private desktop (chore C26): the error mode cannot stop the hard error a process raises when it fails during loader
// init (0xC0000142), and under heavy parallel load the interactive desktop's heap runs out, which is a likely cause of
// those failures. The tree therefore starts on a private non-interactive window station and desktop with its own heap
// (MG_JOB_RUN_DESKTOP_HEAP_KB, default 8192 KB); a nested runner reuses it. If it cannot be made (or
// MG_JOB_RUN_DESKTOP=0) one stderr line gives the reason and the tree runs on the current desktop as before.
//
// Full speed (2026-12-21): each process of the tree, and each compiler of the shared sccache server, is asked to run
// unthrottled, because Windows otherwise keeps background work on the slow cores while nobody uses the screen. The
// server's part is one hidden keeper (job-run-server.exe, a copy of this program) that ends with the server.
// MG_JOB_RUN_FULL_SPEED=0 turns this off. Details: src/platform/tree_runner_windows.cpp.
//
// Elsewhere the command replaces the runner (execvp): the same exit code and the same process, no tree guarantee.
//
// The command line is passed to the child exactly as the runner received it (Windows: the raw text after the runner's
// own name), so quoting for cmd is unchanged by the runner. MG-987: the Windows job-object code (unchanged) and the
// POSIX exec live in the platform seam, mg::platform::runOwnedTree (src/platform/tree_runner_windows.cpp and
// tree_runner_posix.cpp, selected by CMake); this tool has no platform branch of its own.
#include "midigenesis/core/platform.h"

int main(int argc, char** argv) { return mg::platform::runOwnedTree(argc, argv); }
