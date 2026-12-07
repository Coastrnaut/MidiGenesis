// mg_error_mode_probe (governance.job_run): prints the process error mode it inherited, as "error mode: <n>", so the
// test can prove that a process started under mg_job_run (directly or through cmake, which starts processes the way
// ctest does) has SEM_FAILCRITICALERRORS and SEM_NOGPFAULTERRORBOX set before its own code runs. A test that fails
// during loader init (0xC0000142) never reaches its own SetErrorMode, so only this inherited mode keeps the system from
// showing a modal "Application Error" dialog. The probe itself changes nothing.
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <cstdio>

int main() {
#if defined(_WIN32)
    std::printf("error mode: %u\n", static_cast<unsigned>(GetErrorMode()));
#else
    std::printf("error mode: none (not Windows)\n");
#endif
    return 0;
}
