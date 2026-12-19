// MG-2022 no-network launch on Linux: a seccomp-BPF filter installed in the child between fork and exec. It refuses
// socket() with EACCES for every address family except AF_UNIX, refuses io_uring_setup (io_uring can create sockets),
// refuses x32 calls and kills the process on a foreign architecture. no_new_privs is set first, as seccomp requires
// for an unprivileged process. The filter survives exec and is inherited by every child process.
#include "midigenesis/core/net_isolation.h"

#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace mg::platform {

namespace {

#if defined(__x86_64__)
constexpr unsigned kArch = AUDIT_ARCH_X86_64;
#elif defined(__aarch64__)
constexpr unsigned kArch = AUDIT_ARCH_AARCH64;
#else
constexpr unsigned kArch = 0;  // unsupported: isolation unavailable, so the start is refused
#endif

}  // namespace

NoNetworkLaunch noNetworkLaunch(const std::string& program, const std::vector<std::string>& args) {
    NoNetworkLaunch l;
    l.required = true;
    l.mechanism = "seccomp";
    l.program = program;
    l.args = args;
    const char* forced = std::getenv("MG_TEST_NET_ISOLATION");
    if (forced && std::strcmp(forced, "unavailable") == 0) {
        l.why = "isolation switched off by MG_TEST_NET_ISOLATION";
        return l;
    }
    if (kArch == 0) {
        l.why = "no seccomp filter for this processor architecture";
        return l;
    }
    l.supported = true;
    l.childHook = true;
    return l;
}

bool denyNetworkInThisProcess() {
    if (kArch == 0) return false;
    constexpr unsigned kErrno = SECCOMP_RET_ERRNO | (EACCES & SECCOMP_RET_DATA);
    struct sock_filter filter[] = {
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, arch)),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, kArch, 1, 0),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_KILL_PROCESS),
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)),
#if defined(__x86_64__)
        BPF_JUMP(BPF_JMP | BPF_JGE | BPF_K, 0x40000000u, 0, 1),  // x32 calls (__X32_SYSCALL_BIT)
        BPF_STMT(BPF_RET | BPF_K, kErrno),
#endif
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, __NR_io_uring_setup, 0, 1),
        BPF_STMT(BPF_RET | BPF_K, kErrno),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, __NR_socket, 1, 0),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, args[0])),  // the domain (low 32 bits)
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AF_UNIX, 0, 1),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
        BPF_STMT(BPF_RET | BPF_K, kErrno),
    };
    struct sock_fprog prog = {static_cast<unsigned short>(sizeof(filter) / sizeof(filter[0])), filter};
    if (::prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) return false;
    return ::syscall(__NR_seccomp, SECCOMP_SET_MODE_FILTER, 0, &prog) == 0;
}

}  // namespace mg::platform
