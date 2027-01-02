// Fault-injection helper process for crashes during a manual edit in the studio document (MG-562).
// Usage: fault_edit_child <song-folder> <point> [<statement> <before|after>]
// Attaches a StudioDocument to a new song folder (the studio's own attach path; autosave debounce 500 ms, maximum delay
// 2000 ms - the studio window's settings), stores the seed and one acknowledged edit A (flushAutosave returned, badge
// "Saved"), prints "ACK <json>" and then, depending on <point>:
//   drag               a drag preview B is shown (transient, never stored)                  -> READY
//   debounce           a completed edit C is pending inside the debounce window (badge "Unsaved changes", no event
//                      loop runs, so the timer cannot store it)                               -> READY
//   debounce-elapsed   a completed edit C, then the event loop runs 2600 ms (beyond the 2000 ms maximum delay): the
//                      autosave timer stores it. badgeAtLimit is the badge then; a save under way may end (30 s) -> READY
//   commit             a completed edit C is stored by flushAutosave; blocks at statement <statement> of that write
//                      transaction (before it runs or after it ran)                          -> READY
//   count              like commit without blocking; prints "STMT <n> <verb>" per statement and "DONE"; exit 0
//   acked              a completed edit C stored by flushAutosave (badge "Saved")            -> READY
// The JSON carries the score hashes of A, B and C, the badge state and the crash fingerprint where it can be read. The
// test kills the process at READY (TerminateProcess). Offline; no provider exists here.
#include "mg_test_main.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QDeadlineTimer>
#include <QEventLoop>
#include <QTimer>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "document.h"
#include "fault_child_support.h"
#include "fault_oracle.h"
#include "fault_pipeline.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::fault;

namespace {

constexpr const char* kTool = "fault_edit_child";

std::string scoreHash(const Composition& c) { return sha256Hex(toJson(c).dump()); }

Composition withBassPitch(const Composition& base, int note, int delta) {
    Composition c = base;
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += delta;  // unlocked Bass notes only (note 0 is locked)
    return c;
}

std::string verb(const std::string& sql) {
    const auto s = sql.find_first_not_of(" \t\r\n");
    if (s == std::string::npos) return "?";
    const auto e = sql.find_first_of(" \t\r\n(", s);
    return sql.substr(s, e == std::string::npos ? std::string::npos : e - s);
}

}  // namespace

MG_TEST_MAIN_ARGS(fault_edit_child, int argc, char** argv) {
    QApplication app(argc, argv);  // QT_QPA_PLATFORM=offscreen is inherited from the test: no window is ever shown
    if (argc < 3) {
        std::fprintf(stderr, "usage: fault_edit_child <song-folder> <point> [<statement> <before|after>]\n");
        return 2;
    }
    const std::string folder = argv[1], point = argv[2];
    int killStmt = -1;
    bool killAfter = false;
    if (point == "commit") {
        if (argc != 5) return 2;
        killStmt = std::atoi(argv[3]);
        killAfter = std::string(argv[4]) == "after";
    }
    gui::StudioDocument doc;
    if (auto st = doc.attachWorkspace(QString::fromStdString(folder), QStringLiteral("Edit crash")); !st.ok()) return childFail(kTool, st.error());
    if (auto st = doc.setAutosaveOptions(ws::AutosaveOptions{500, 2000}); !st.ok()) return childFail(kTool, st.error());
    doc.setComposition(crashSeedSong(), QStringLiteral("seed"));
    if (!doc.flushAutosave()) return childFail(kTool, Error{doc.lastErrorCode().toStdString(), "seed not stored"});
    const Composition a = withBassPitch(doc.comp(), 1, 2);
    doc.setComposition(a, QStringLiteral("edit A"));
    if (!doc.flushAutosave()) return childFail(kTool, Error{doc.lastErrorCode().toStdString(), "edit A not stored"});
    const Composition b = withBassPitch(a, 2, 5);  // drag preview
    const Composition c = withBassPitch(a, 3, -3);  // the next completed edit
    auto& store = dynamic_cast<ws::SqliteWorkspaceStore&>(doc.workspaceService()->store());
    auto fp = crashFingerprint(store);
    if (!fp.ok()) return childFail(kTool, fp.error());
    Json j = fp.value();
    j["scoreA"] = Json(scoreHash(a));
    j["scoreB"] = Json(scoreHash(b));
    j["scoreC"] = Json(scoreHash(c));
    j["badge"] = Json(std::string(ws::badgeStateName(doc.saveBadge().state)));
    j["debounceMs"] = Json(std::int64_t{500});
    j["maxDelayMs"] = Json(std::int64_t{2000});
    ack(j);
    const auto state = [&](Json out) {
        out["badge"] = Json(std::string(ws::badgeStateName(doc.saveBadge().state)));
        out["badgeText"] = Json(doc.saveBadge().text);
        out["pending"] = Json(doc.hasPendingEdits());
        out["shown"] = Json(scoreHash(doc.comp()));
        return out;
    };

    if (point == "drag") {
        doc.beginPreview(b);
        readyAndBlock(point, state(j));
    }
    if (point == "debounce") {
        doc.setComposition(c, QStringLiteral("edit C"));
        readyAndBlock(point, state(j));
    }
    if (point == "debounce-elapsed") {
        doc.setComposition(c, QStringLiteral("edit C"));
        QEventLoop loop;
        QTimer::singleShot(2600, &loop, &QEventLoop::quit);
        loop.exec();
        const std::string atLimit = ws::badgeStateName(doc.saveBadge().state);
        for (QDeadlineTimer end(30000); atLimit == "saving" && doc.hasPendingEdits() && !end.hasExpired();) {  // a slow disk
            QTimer::singleShot(20, &loop, &QEventLoop::quit);
            loop.exec();
        }
        Json out = state(j);
        out["badgeAtLimit"] = Json(atLimit);
        auto after = crashFingerprint(store);
        if (after.ok()) out["after"] = after.value();
        readyAndBlock(point, out);
    }
    if (point == "commit" || point == "count") {
        doc.setComposition(c, QStringLiteral("edit C"));
        store.setStatementHookForTest([&](const ws::StatementInfo& i) -> std::optional<Error> {
            if (point == "count" && i.phase == ws::StatementPhase::Before) {
                std::printf("STMT %d %s\n", i.index, verb(i.sql).c_str());
                std::fflush(stdout);
            }
            if (point == "commit" && i.index == killStmt && (i.phase == ws::StatementPhase::After) == killAfter) {
                Json k = j;
                k["statement"] = Json(static_cast<std::int64_t>(i.index));
                k["verb"] = Json(verb(i.sql));
                k["badge"] = Json(std::string(ws::badgeStateName(doc.saveBadge().state)));
                readyAndBlock(point, k);
            }
            return std::nullopt;
        });
        const bool stored = doc.flushAutosave();
        store.setStatementHookForTest({});
        if (!stored) return childFail(kTool, Error{doc.lastErrorCode().toStdString(), "edit C not stored"});
        if (point == "count") {
            std::printf("DONE\n");
            std::fflush(stdout);
            return 0;
        }
        std::fprintf(stderr, "%s: statement %d was not reached\n", kTool, killStmt);
        return 3;
    }
    if (point == "acked") {
        doc.setComposition(c, QStringLiteral("edit C"));
        if (!doc.flushAutosave()) return childFail(kTool, Error{doc.lastErrorCode().toStdString(), "edit C not stored"});
        Json out = state(j);
        auto after = crashFingerprint(store);
        if (!after.ok()) return childFail(kTool, after.error());
        out["after"] = after.value();
        readyAndBlock(point, out);
    }
    std::fprintf(stderr, "%s: unknown point %s\n", kTool, point.c_str());
    return 2;
}
