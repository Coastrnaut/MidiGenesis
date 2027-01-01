// MG-2435 (R8-162 AC-1, extends MG-322): a copied song folder is a song of its own with the same head, and every spelling of
// a song's path opens the same song. Temporary folders only; no provider, no network.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg::ws;
namespace fs = std::filesystem;

namespace {
mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Copy";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Seen {
    std::string error;  // "" when it opened
    std::string message;
    std::string workspace, head, score;
    bool operator==(const Seen& o) const { return error == o.error && workspace == o.workspace && head == o.head && score == o.score; }
};
// Opens the song folder as the programs do, stores a version when `offset` is given, and closes it again.
Seen visit(const QString& dir, int offset = -1) {
    Seen s;
    auto opened = openExistingWorkspaceDirectory(dir.toStdString(), "test");
    if (!opened.ok()) return {opened.error().code, opened.error().message, {}, {}, {}};
    if (opened->readOnly) return {"read-only", {}, {}, {}, {}};
    auto svc = WorkspaceService::open(*opened->store);
    if (!svc.ok()) return {svc.error().code, svc.error().message, {}, {}, {}};
    if (offset >= 0) {
        const auto base = svc->snapshot("main").value();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = base.token.str();
        r.proposed = envelopeFromScore(scoreWith(offset)).value();
        r.reason = "edit";
        if (auto c = svc->commit(r, Actor::user()); !c.ok()) return {c.error().code, c.error().message, {}, {}, {}};
    }
    const auto head = svc->snapshot("main").value();
    s.workspace = svc->info().id.str();
    s.head = head.revision.id.str();
    s.score = mg::toJson(head.envelope.score).dump();
    return s;
}
bool makeSong(const QString& dir) {
    if (!QDir().mkpath(dir)) return false;
    auto opened = openWorkspaceDirectory(dir.toStdString(), "test");
    return opened.ok() && WorkspaceService::create(*opened->store, "Copy").ok();
}
}  // namespace

class WorkspaceCopyPathCheck : public QObject {
    Q_OBJECT
private slots:
    void copiedFolder() {
        QTemporaryDir tmp;
        const QString original = tmp.filePath("original"), copy = tmp.filePath("elsewhere/copy");
        QVERIFY(makeSong(original));
        const Seen first = visit(original, 0);
        QVERIFY2(first.error.empty(), first.error.c_str());
        QVERIFY(QDir().mkpath(tmp.filePath("elsewhere")));
        std::error_code ec;
        fs::copy(mg::pathFromUtf8(original.toStdString()), mg::pathFromUtf8(copy.toStdString()), fs::copy_options::recursive, ec);
        QVERIFY2(!ec, ec.message().c_str());
        const Seen copied = visit(copy);
        QVERIFY2(copied == first, (copied.error + " " + copied.message).c_str());
        // a change to one never reaches the other
        const Seen changedCopy = visit(copy, 4);
        QVERIFY2(changedCopy.error.empty() && changedCopy.head != first.head, changedCopy.error.c_str());
        QVERIFY(visit(original) == first);
        const Seen changedOriginal = visit(original, 7);
        QVERIFY2(changedOriginal.error.empty() && changedOriginal.head != first.head, changedOriginal.error.c_str());
        QVERIFY(visit(copy) == changedCopy);
    }

    void pathSpellings() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("folder/song");
        QVERIFY(makeSong(song));
        const Seen want = visit(song, 0);
        QVERIFY2(want.error.empty(), want.error.c_str());
        const QString before = QDir::currentPath();
        QVERIFY(QDir::setCurrent(tmp.path()));
        const Seen relative = visit(QStringLiteral("folder/song"));
        const Seen dotted = visit(QStringLiteral("./folder/../folder/song"));
        QVERIFY(QDir::setCurrent(before));
        QVERIFY2(relative == want, (relative.error + " " + relative.message).c_str());
        QVERIFY2(dotted == want, (dotted.error + " " + dotted.message).c_str());
        const Seen trailing = visit(song + QLatin1Char('/'));
        QVERIFY2(trailing == want, (trailing.error + " " + trailing.message).c_str());

        // a symbolic link in a parent folder
        const QString link = tmp.filePath("link");
        std::error_code ec;
        fs::create_directory_symlink(mg::pathFromUtf8(tmp.filePath("folder").toStdString()), mg::pathFromUtf8(link.toStdString()), ec);
        if (ec) {
            std::printf("link row skipped: this computer does not let the test make a symbolic link\n");
            return;
        }
        const Seen linked = visit(link + QStringLiteral("/song"));
#if defined(Q_OS_WIN)
        // Windows opens the path as given (the platform seam changes nothing there): the same song, never a second one.
        QVERIFY2(linked == want, (linked.error + " " + linked.message).c_str());
#else
        QCOMPARE(QString::fromStdString(linked.error), QStringLiteral("ws.store.permission"));
#if defined(Q_OS_MACOS)
        QVERIFY2(linked.message.find("/link") != std::string::npos, linked.message.c_str());  // names the link
#endif
#endif
        QVERIFY(visit(song) == want);
    }
};

MG_QTEST_MAIN(workspace_copy_path_check, WorkspaceCopyPathCheck)
#include "workspace_copy_path_check.moc"
