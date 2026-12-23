// MG-4167 test helper: another program looking at a song file. Usage:
//   song_lock_probe lock <db>  POSIX: asks the system (fcntl F_GETLK, a write-lock request on SQLite's shared range,
//                              0x40000002 for 510 bytes) whether some program holds a lock there; prints "held <pid>"
//                              or "free". Its own descriptor only ever carries this program's (absent) locks.
//                              Windows: prints "skipped" (record locks are not dropped by closing another handle there).
//   song_lock_probe hold <db>  opens the song for writing through the store, reads its head, prints "open", waits for
//                              one line on stdin, closes the store (the engine's last-user check runs here), prints
//                              "closed".
//   song_lock_probe head <db>  opens the song read-only through the store and prints "head <revision id>".
// Any failure prints "failed <reason>" and exits 2. Made-up songs in a temporary folder only; offline.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <iostream>
#include <memory>
#include <string>

#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif

#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

int failed(const std::string& why) {
    std::printf("failed %s\n", why.c_str());
    std::fflush(stdout);
    return 2;
}

int lockMode(const std::string& db) {
#ifdef _WIN32
    (void)db;
    std::printf("skipped\n");
    return 0;
#else
    const int fd = ::open(db.c_str(), O_RDONLY);
    if (fd < 0) return failed("cannot open the song file");
    struct flock fl {};
    fl.l_type = F_WRLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start = 0x40000000 + 2;  // SQLite's PENDING_BYTE + 2: the shared range
    fl.l_len = 510;
    const int rc = ::fcntl(fd, F_GETLK, &fl);
    ::close(fd);
    if (rc != 0) return failed("F_GETLK failed");
    if (fl.l_type == F_UNLCK) std::printf("free\n");
    else std::printf("held %ld\n", static_cast<long>(fl.l_pid));
    std::fflush(stdout);
    return 0;
#endif
}

std::string headOf(SqliteWorkspaceStore& store, std::string& why) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) { why = svc.error().code; return {}; }
    auto snap = svc.value().snapshot("main");
    if (!snap.ok()) { why = snap.error().code; return {}; }
    return snap.value().revision.id.str();
}

}  // namespace

MG_TEST_MAIN_ARGS(song_lock_probe, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 3) return failed("usage: song_lock_probe lock|hold|head <db>");
    const std::string mode = argv[1];
    const std::string db = argv[2];
    if (mode == "lock") return lockMode(db);
    std::string why;
    if (mode == "hold") {
        auto s = SqliteWorkspaceStore::open(db, SqliteOptions{});
        if (!s.ok()) return failed(s.error().code);
        if (headOf(*s.value(), why).empty()) return failed(why);
        std::printf("open\n");
        std::fflush(stdout);
        std::string line;
        std::getline(std::cin, line);
        s.value().reset();
        std::printf("closed\n");
        std::fflush(stdout);
        return 0;
    }
    if (mode == "head") {
        SqliteOptions ro;
        ro.readOnly = true;
        auto s = SqliteWorkspaceStore::open(db, ro);
        if (!s.ok()) return failed(s.error().code + " " + s.error().message);
        const std::string head = headOf(*s.value(), why);
        if (head.empty()) return failed(why);
        std::printf("head %s\n", head.c_str());
        std::fflush(stdout);
        return 0;
    }
    return failed("unknown mode");
}
