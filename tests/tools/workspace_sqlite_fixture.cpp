// MG-323: writes a small workspace through SqliteWorkspaceStore + WorkspaceService for the independent Python oracle
// (tests/scripts/test_workspace_sqlite_oracle.py). Usage: workspace_sqlite_fixture <directory>
// Creates <directory>/workspace.sqlite (replacing an old one), commits on main, a draft branch with an agent patch, a
// merge, a lock change and a checkpoint, closes the store and prints one JSON line with the expected counts.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>

#include <cstdio>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
mg::Composition score(int offset, bool lock = false) {
    mg::Composition c;
    c.title = "Oracle fixture";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 62 + i + offset;
        n.locked = lock && i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
ChangeRequest req(const Snapshot& s, mg::Composition c, ChangeKind k, const char* reason) {
    ChangeRequest r;
    r.branch = s.branch.name;
    r.baseToken = s.token.str();
    r.proposed = envelopeFromScore(std::move(c)).value();
    r.kind = k;
    r.reason = reason;
    return r;
}
int fail(const mg::Error& e) {
    std::fprintf(stderr, "workspace_sqlite_fixture: %s: %s\n", e.code.c_str(), e.message.c_str());
    return 1;
}
}  // namespace

MG_TEST_MAIN_ARGS(workspace_sqlite_fixture, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2) {
        std::fprintf(stderr, "usage: workspace_sqlite_fixture <directory>\n");
        return 2;
    }
    const QString dir = QString::fromLocal8Bit(argv[1]);
    QDir().mkpath(dir);
    const QString path = QDir(dir).filePath(QStringLiteral("workspace.sqlite"));
    for (const char* suffix : {"", "-wal", "-shm"}) QFile::remove(path + QString::fromLatin1(suffix));
    {
        auto store = SqliteWorkspaceStore::open(path.toUtf8().toStdString());
        if (!store.ok()) return fail(store.error());
        auto svc = WorkspaceService::create(*store.value(), "Oracle fixture");
        if (!svc.ok()) return fail(svc.error());
        auto& s = svc.value();
        for (int i = 1; i <= 3; ++i) {
            auto r = s.commit(req(s.snapshot("main").value(), score(i), ChangeKind::ManualEdit, "edit"), Actor::user());
            if (!r.ok()) return fail(r.error());
        }
        auto draft = s.createBranch("arranger-draft", BranchKind::Draft, "main", Actor::agent("arranger"));
        if (!draft.ok()) return fail(draft.error());
        auto patch = s.commit(req(s.snapshot("arranger-draft").value(), score(7), ChangeKind::AgentPatch, "idea"), Actor::agent("arranger"));
        if (!patch.ok()) return fail(patch.error());
        auto merge = req(s.snapshot("main").value(), score(7), ChangeKind::Merge, "approve idea");
        merge.mergeParents = {patch->revision};
        if (auto r = s.commit(merge, Actor::user()); !r.ok()) return fail(r.error());
        if (auto r = s.commit(req(s.snapshot("main").value(), score(7, true), ChangeKind::LockChange, "lock"), Actor::user()); !r.ok())
            return fail(r.error());
        if (auto r = s.checkpoint("main", CheckpointReason::Close, std::string("MGL 1\n// draft"), Actor::user()); !r.ok())
            return fail(r.error());
    }
    // 1 initial + 3 edits + 1 agent patch + 1 merge + 1 lock change.
    mg::Json out = mg::Json::object();
    out["path"] = path.toUtf8().toStdString();
    out["revisions"] = 7;
    out["branches"] = 2;
    out["checkpoints"] = 1;
    out["mergeParents"] = 1;
    std::printf("%s\n", out.dump().c_str());
    return 0;
}
