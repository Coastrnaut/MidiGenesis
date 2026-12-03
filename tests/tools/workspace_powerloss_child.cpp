// MG-351: helper process for tests/workspace_qt/test_workspace_powerloss.cpp (test time only, offline).
// Usage: workspace_powerloss_child <db> <saves> [--count | --kill <save> <statement> <before|after>]
// Opens <db> (creating the song workspace when the file is new), prints "READY <versions>", then commits <saves>
// versions on main through WorkspaceService::commit. After each successful commit it prints
// "ACK <n> <version id> <envelope hash>" and flushes. --count prints "STATEMENTS <n> <k>" after save n (k statements of
// its write transaction, COMMIT included). --kill makes the test statement hook terminate this process immediately
// (TerminateProcess on itself, exit code 9) in save <save> at statement <statement>, before or after it ran: no
// destructors, no store close, no flush. Exit codes: 0 done ("DONE"), 9 killed, 2 usage, 3 open/commit error.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition score(int offset) {
    mg::Composition c;
    c.title = "Power loss";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 24; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 40 + (i * 5 + offset) % 48;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

int usage() {
    std::fprintf(stderr, "usage: workspace_powerloss_child <db> <saves> [--count | --kill <save> <statement> <before|after>]\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_powerloss_child, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) return usage();
    const std::string db = argv[1];
    const int saves = std::atoi(argv[2]);
    bool count = false;
    int killSave = -1, killStatement = -1;
    bool killAfter = false;
    if (argc >= 4) {
        const std::string mode = argv[3];
        if (mode == "--count") count = true;
        else if (mode == "--kill" && argc >= 7) {
            killSave = std::atoi(argv[4]);
            killStatement = std::atoi(argv[5]);
            killAfter = std::string(argv[6]) == "after";
        } else
            return usage();
    }
    auto store = SqliteWorkspaceStore::open(db);
    if (!store.ok()) {
        std::fprintf(stderr, "open: %s %s\n", store.error().code.c_str(), store.error().message.c_str());
        return 3;
    }
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) svc = WorkspaceService::create(*store.value(), "power loss");
    if (!svc.ok()) {
        std::fprintf(stderr, "service: %s\n", svc.error().code.c_str());
        return 3;
    }
    auto history = svc.value().history("main", kMaxHistoryLimit);
    const std::size_t existing = history.ok() ? history.value().size() : 0;
    std::cout << "READY " << existing << std::endl;

    int current = 0;     // save number in progress (1-based)
    int statements = 0;  // statements of the current save's write transaction
    store.value()->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
        if (i.phase == StatementPhase::Before) statements = i.index;
        if (current == killSave && i.index == killStatement && (i.phase == StatementPhase::After) == killAfter) {
            std::cout.flush();
            TerminateProcess(GetCurrentProcess(), 9);
        }
        return std::nullopt;
    });
    for (int n = 1; n <= saves; ++n) {
        current = n;
        statements = 0;
        auto head = svc.value().snapshot("main");
        if (!head.ok()) return 3;
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.value().token.str();
        r.proposed = envelopeFromScore(score(static_cast<int>(existing) + n)).value();
        r.reason = "power-loss save " + std::to_string(n);
        auto c = svc.value().commit(r, Actor::user());
        if (!c.ok()) {
            std::fprintf(stderr, "commit: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
            return 3;
        }
        auto now = svc.value().snapshot("main");
        if (!now.ok()) return 3;
        std::cout << "ACK " << n << " " << now.value().revision.id.str() << " " << now.value().revision.envelopeHash << std::endl;
        if (count) std::cout << "STATEMENTS " << n << " " << statements << std::endl;
    }
    std::cout << "DONE" << std::endl;
    return 0;
}
