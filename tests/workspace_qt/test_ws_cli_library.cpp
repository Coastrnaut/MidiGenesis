// MG-1635 backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy: `midigenesis_ws library rebuild` keeps the bytes of a
// damaged library file in a new file beside it before it writes the new library.
#include "mg_test_main.h"
#include <map>
#include <set>
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/workspace/library_index.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli_support.h"

using namespace wstest;

namespace {
// MG-3116: a song with `n` versions (the creation version, then n - 1 edits on main).
void makeSong(const QString& dir, const std::string& title, int n) {
    QVERIFY(QDir().mkpath(dir));
    auto opened = mg::ws::openWorkspaceDirectory(u8(dir), "test-ws-cli-library");
    QVERIFY(opened.ok() && !opened->readOnly);
    auto svc = mg::ws::WorkspaceService::create(*opened->store, title);
    QVERIFY(svc.ok());
    for (int i = 1; i < n; ++i) {
        auto head = svc->snapshot("main");
        QVERIFY(head.ok());
        mg::Composition score;
        mg::Track track;
        track.id = score.allocateId();
        track.name = "Lead";
        mg::Note note;
        note.id = score.allocateId();
        note.duration = 480;
        note.pitch = 60 + i;
        track.notes.push_back(note);
        score.tracks.push_back(track);
        mg::ws::ChangeRequest change;
        change.branch = "main";
        change.baseToken = head->token.str();
        change.proposed = mg::ws::envelopeFromScore(score).value();
        change.reason = "edit " + std::to_string(i);
        QVERIFY(svc->commit(change, mg::ws::Actor::user()).ok());
    }
}

// One more version on main of an existing song, and a second branch from it.
void addVersionAndBranch(const QString& dir) {
    auto opened = mg::ws::openWorkspaceDirectory(u8(dir), "test-ws-cli-library");
    QVERIFY(opened.ok() && !opened->readOnly);
    auto svc = mg::ws::WorkspaceService::open(*opened->store);
    QVERIFY(svc.ok());
    auto head = svc->snapshot("main");
    QVERIFY(head.ok());
    mg::Composition score = head->envelope.score;
    mg::Track track;
    track.id = score.allocateId();
    track.name = "Added";
    score.tracks.push_back(track);
    mg::ws::ChangeRequest change;
    change.branch = "main";
    change.baseToken = head->token.str();
    change.proposed = mg::ws::envelopeFromScore(score).value();
    change.reason = "one more version";
    QVERIFY(svc->commit(change, mg::ws::Actor::user()).ok());
    QVERIFY(svc->createBranch("Second idea", mg::ws::BranchKind::Alternative, "main", mg::ws::Actor::user()).ok());
}

using Counts = std::pair<std::int64_t, std::int64_t>;  // versions, branches
QString canon(const QString& p) { return QFileInfo(p).canonicalFilePath(); }

// The folder's own counts: versions from `history --json`, branches from the song itself.
Counts ownCounts(const QString& dir) {
    const mg::Json history = runCli({"history", u8(dir), "--json"}).json();
    std::int64_t branches = -1;
    auto opened = mg::ws::openWorkspaceDirectory(u8(dir), "test-ws-cli-library");
    if (opened.ok())
        if (auto svc = mg::ws::WorkspaceService::open(*opened->store); svc.ok())
            if (auto bs = svc->branches(); bs.ok()) branches = static_cast<std::int64_t>(bs->size());
    return {static_cast<std::int64_t>(history["revisions"].size()), branches};
}

// canonical path -> counts, from the library entry of `id`.
std::map<QString, Counts> placesFromJson(const mg::Json& list, const std::string& id) {
    std::map<QString, Counts> out;
    for (const auto& e : list["entries"].asArray())
        if (e["id"].asString() == id)
            for (const auto& l : e["locations"].asArray())
                out[canon(QString::fromStdString(l["path"].asString()))] = {l["versions"].asInt(), l["branches"].asInt()};
    return out;
}
std::string copyLine(const std::string& path, const Counts& c) {
    return "    copy: " + path + "  versions " + std::to_string(c.first) + ", branches " + std::to_string(c.second) + "\n";
}
// MG-3116: the test's one judgement of a library list, in JSON and as printed text: "" when each place of `id` shows its own
// counts in both, otherwise what is wrong. The program's lists and the planted ones go through the same judgement.
std::string wrongCounts(const mg::Json& list, const std::string& text, const std::string& id, const std::map<QString, Counts>& own) {
    if (placesFromJson(list, id) != own) return "json: " + list.dump();
    for (const auto& e : list["entries"].asArray())
        if (e["id"].asString() == id)
            for (const auto& l : e["locations"].asArray()) {
                const std::string path = l["path"].asString(), line = copyLine(path, own.at(canon(QString::fromStdString(path))));
                if (text.find(line) == std::string::npos) return "text: " + line + " is not in\n" + text;
            }
    return {};
}
// The program's JSON list and text with the counts of every place of `id` changed by `change`.
template <class F>
std::pair<mg::Json, std::string> withCounts(mg::Json list, std::string text, const std::string& id, F change) {
    for (auto& e : list["entries"].mutArray())
        if (e["id"].asString() == id)
            for (auto& l : e["locations"].mutArray()) {
                const Counts was{l["versions"].asInt(), l["branches"].asInt()}, now = change(was);
                const std::string line = copyLine(l["path"].asString(), was);
                if (const auto at = text.find(line); at != std::string::npos) text.replace(at, line.size(), copyLine(l["path"].asString(), now));
                l["versions"] = mg::Json(now.first);
                l["branches"] = mg::Json(now.second);
            }
    return {list, text};
}
// MG-3116: one song in two places (the original and a restored backup), one of them edited: the library list shows
// each place's own version and branch counts (4 and 2 in the edited copy, 3 and 1 in the other), in text and JSON. The same
// judgement refuses the program's list with the newest copy's counts everywhere, and with only its branch count everywhere, in
// the JSON alone and in the text alone.
void twoPlacesJourney(const QString& tmpRoot, bool editOriginal) {
    const QString root = QDir(tmpRoot).filePath(editOriginal ? "j-original" : "j-restored");
    const QString a = QDir(root).filePath("a"), b = QDir(root).filePath("b"), index = QDir(root).filePath("songs.library.json");
    const QString song = QDir(a).filePath("S"), copy = QDir(b).filePath("R");
    QVERIFY(QDir().mkpath(b));
    makeSong(song, "Two Places", 3);
    const Out made = runCli({"backup", u8(song), "--json"});
    QVERIFY2(made.code == 0, made.out.c_str());
    const Out restored = runCli({"restore", made.json()["backup"].asString(), "--into", u8(copy), "--json"});
    QVERIFY2(restored.code == 0, restored.out.c_str());
    const std::string id = runCli({"info", u8(song), "--json"}).json()["workspace"]["id"].asString();
    QVERIFY(!id.empty());
    QCOMPARE(runCli({"info", u8(copy), "--json"}).json()["workspace"]["id"].asString(), id);
    auto listJson = [&] {
        const Out r = runCli({"library", "rebuild", "--index", u8(index), "--root", u8(a), "--root", u8(b), "--json"});
        if (r.code != 0) qWarning("%s", r.out.c_str());
        return runCli({"library", "list", "--index", u8(index), "--json"}).json();
    };
    // Before any edit both places have 3 versions and 1 branch.
    const auto before = placesFromJson(listJson(), id);
    QCOMPARE(before.size(), std::size_t(2));
    for (const auto& [path, counts] : before) QVERIFY((counts == Counts{3, 1}));

    addVersionAndBranch(editOriginal ? song : copy);
    const mg::Json list = listJson();
    const Out text = runCli({"library", "list", "--index", u8(index)});
    QCOMPARE(text.code, 0);
    std::size_t entries = 0;
    for (const auto& e : list["entries"].asArray())
        if (e["id"].asString() == id) {
            ++entries;
            QCOMPARE(e["state"].asString(), std::string("ambiguous"));
            std::set<QString> others;
            for (const auto& p : e["otherPaths"].asArray()) others.insert(canon(QString::fromStdString(p.asString())));
            QVERIFY2(others == (std::set<QString>{canon(song), canon(copy)}), list.dump().c_str());
        }
    QCOMPARE(entries, std::size_t(1));
    const std::map<QString, Counts> own = {{canon(song), ownCounts(song)}, {canon(copy), ownCounts(copy)}};
    QVERIFY((own.at(canon(editOriginal ? song : copy)) == Counts{4, 2}));
    QVERIFY((own.at(canon(editOriginal ? copy : song)) == Counts{3, 1}));
    const std::string wrong = wrongCounts(list, text.out, id, own);
    QVERIFY2(wrong.empty(), wrong.c_str());
    // planted-newest-everywhere: every place shows the edited copy's counts; planted-newest-branches: its own versions, but
    // the edited copy's branch count.
    const Counts newest = own.at(canon(editOriginal ? song : copy));
    const auto everywhere = withCounts(list, text.out, id, [&](Counts) { return newest; });
    const auto branches = withCounts(list, text.out, id, [&](Counts c) { return Counts{c.first, newest.second}; });
    for (const auto& [plantedList, plantedText] : {everywhere, branches}) {
        QVERIFY2(wrongCounts(plantedList, text.out, id, own).rfind("json: ", 0) == 0, "a JSON list with the newest copy's counts is accepted");
        QVERIFY2(wrongCounts(list, plantedText, id, own).rfind("text: ", 0) == 0, "a text list with the newest copy's counts is accepted");
    }
}
}  // namespace

class TestWsCliLibrary : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    QString index_, rootA_, rootB_;

    QStringList copies() const { return QDir(tmp_.path()).entryList({"songs.library.json.damaged-*"}, QDir::Files); }
    Out rebuild() const { return runCli({"library", "rebuild", "--index", u8(index_), "--root", u8(rootA_), "--root", u8(rootB_), "--json"}); }

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        index_ = tmp_.filePath("songs.library.json");
        rootA_ = tmp_.filePath("a");
        rootB_ = tmp_.filePath("b");
        QVERIFY(QDir().mkpath(rootA_) && QDir().mkpath(rootB_));
        QCOMPARE(runCli({"create", u8(QDir(rootA_).filePath("one.mgworkspace")), "--title", "One"}).code, 0);
        QCOMPARE(runCli({"create", u8(QDir(rootB_).filePath("two.mgworkspace")), "--title", "Two"}).code, 0);
    }

    void aLibraryInOrderIsNotCopied() {
        Out r = rebuild();  // no library file yet
        QCOMPARE(r.code, 0);
        QCOMPARE(r.json()["keptCopy"].asString(), std::string());
        r = rebuild();  // a library in order
        QCOMPARE(r.code, 0);
        QCOMPARE(r.json()["keptCopy"].asString(), std::string());
        QVERIFY(copies().isEmpty());
    }

    void damagedLibraryIsReportedAndKept() {
        static const char bytes[] = "{\"schema\":\"mg.workspace.library/1\",\"entries\":[\r\n\0\x1a";
        const QByteArray damaged(bytes, static_cast<int>(sizeof(bytes)) - 1);
        QVERIFY(writeBytes(index_, damaged));
        const Out list = runCli({"library", "list", "--index", u8(index_)});
        QCOMPARE(list.code, mg::wscli::kExitIo);
        QVERIFY(list.err.find("ws.library.corrupt") != std::string::npos);
        QCOMPARE(bytesOf(index_), damaged);

        // The other commands that read the library report the damage too and change nothing.
        const std::string someId = "00000000-0000-4000-8000-000000000001";
        for (const char* verb : {"resolve", "forget"}) {
            const Out other = runCli({"library", verb, someId, "--index", u8(index_)});
            QVERIFY2(other.code == mg::wscli::kExitIo && other.err.find("ws.library.corrupt") != std::string::npos, other.err.c_str());
        }
        QCOMPARE(runCli({"library", "opened", u8(QDir(rootA_).filePath("one.mgworkspace")), "--index", u8(index_)}).code, mg::wscli::kExitIo);
        QCOMPARE(bytesOf(index_), damaged);

        // None of the folders exists: refused, and nothing is copied.
        QCOMPARE(runCli({"library", "rebuild", "--index", u8(index_), "--root", u8(tmp_.filePath("gone"))}).code, mg::wscli::kExitIo);
        QVERIFY(copies().isEmpty());
        QCOMPARE(bytesOf(index_), damaged);

        const Out r = rebuild();
        QVERIFY2(r.code == 0, r.out.c_str());
        QCOMPARE(copies().size(), 1);
        const QString kept = QString::fromStdString(r.json()["keptCopy"].asString());
        QCOMPARE(QFileInfo(kept).fileName(), copies().first());
        QCOMPARE(bytesOf(kept), damaged);
        QCOMPARE(runCli({"library", "list", "--index", u8(index_), "--json"}).json()["entries"].size(), std::size_t(2));

        // The text output names the copy as well; a second copy never replaces the first.
        const QByteArray again("not a library");
        QVERIFY(writeBytes(index_, again));
        const Out text = runCli({"library", "rebuild", "--index", u8(index_), "--root", u8(rootA_)});
        QCOMPARE(text.code, 0);
        QVERIFY2(text.out.find("the damaged library file was kept as ") != std::string::npos, text.out.c_str());
        QCOMPARE(copies().size(), 2);
        QCOMPARE(bytesOf(kept), damaged);
    }

    void twoCopiesInOneSecondAndAFailedCopy() {
        const QByteArray damaged("damaged");
        const QString file = tmp_.filePath("other.json");
        QVERIFY(writeBytes(file, damaged));
        const mg::ws::UtcTime now{1765602384000};
        const auto first = mg::ws::keepDamagedLibrary(u8(file), now), second = mg::ws::keepDamagedLibrary(u8(file), now);
        QVERIFY(first.ok() && second.ok());
        QCOMPARE(second.value(), first.value() + "-2");
        QCOMPARE(bytesOf(QString::fromStdString(first.value())), damaged);
        QCOMPARE(bytesOf(QString::fromStdString(second.value())), damaged);

        // A folder in the place of the library file cannot be copied: refused, nothing is written.
        const QString folder = tmp_.filePath("folder.json");
        QVERIFY(QDir().mkpath(folder));
        const Out r = runCli({"library", "rebuild", "--index", u8(folder), "--root", u8(rootA_), "--json"});
        QCOMPARE(r.code, mg::wscli::kExitIo);
        QCOMPARE(r.json()["error"]["code"].asString(), std::string("ws.library.keep_failed"));
        QVERIFY(QFileInfo(folder).isDir());
        QVERIFY(QDir(tmp_.path()).entryList({"folder.json.damaged-*"}, QDir::AllEntries).isEmpty());
    }

    // MG-1635 FR-007: the copy is made, then the new library cannot be written: the error names the copy, and the damaged
    // file keeps its bytes. Another program's hold (Windows) stops the replacing step only.
    void aFailedWriteAfterTheCopyNamesIt() {
#ifndef Q_OS_WIN
        QSKIP("a file that is open elsewhere can be replaced here");
#else
        const QByteArray damaged("damaged, and in use");
        const QString file = tmp_.filePath("held.json");
        QVERIFY(writeBytes(file, damaged));
        QFile hold(file);
        QVERIFY(hold.open(QIODevice::ReadOnly));  // shares reading and writing, not replacing
        const Out r = runCli({"library", "rebuild", "--index", u8(file), "--root", u8(rootA_), "--json"});
        hold.close();
        QCOMPARE(r.code, mg::wscli::kExitIo);
        const QStringList made = QDir(tmp_.path()).entryList({"held.json.damaged-*"}, QDir::Files);
        QCOMPARE(made.size(), 1);
        const mg::Json doc = r.json();
        QCOMPARE(doc["error"]["code"].asString(), std::string("ws.cli.io"));
        const std::string message = doc["error"]["message"].asString();
        QVERIFY2(message.find("the damaged library file was kept as ") != std::string::npos && message.find(u8(made.first())) != std::string::npos,
                 message.c_str());
        QCOMPARE(bytesOf(file), damaged);
        QCOMPARE(bytesOf(tmp_.filePath(made.first())), damaged);
#endif
    }

    void editedOriginalShowsEachPlacesCounts() { twoPlacesJourney(tmp_.path(), true); }
    void editedRestoredShowsEachPlacesCounts() { twoPlacesJourney(tmp_.path(), false); }
    // MG-2214 (T010): `library list` shows each copy's own facts when the library kept them; an older ambiguous entry
    // without them prints as before.
    void libraryListShowsLocations() {
        using namespace mg::ws;
        const QString file = tmp_.filePath("locations.library.json");
        const WorkspaceId song(processIdGenerator().nextUuid().value()), old(processIdGenerator().nextUuid().value());
        auto sight = [](const std::string& path, const WorkspaceId& id, std::uint64_t seq, std::size_t b, bool intr) {
            WorkspaceSighting s;
            s.path = path;
            s.id = id;
            s.title = "Night Drive";
            s.headSequence = seq;
            s.versions = seq;
            s.branches = b;
            s.lastCommit = UtcTime{1000};
            s.interrupted = intr;
            s.interruptedReason = intr ? "agent task left running" : "";
            return s;
        };
        LibraryIndex idx = rebuildLibrary({sight("D:/songs/night", song, 12, 2, false), sight("E:/backup/night", song, 7, 1, true)}, {},
                                          std::nullopt, UtcTime{10});
        LibraryEntry legacy;
        legacy.id = old;
        legacy.title = "Old Copies";
        legacy.state = EntryState::Ambiguous;
        legacy.otherPaths = {"D:/old", "E:/old"};
        idx.entries.push_back(legacy);
        QVERIFY(saveLibrary(u8(file), idx).ok());

        const Out text = runCli({"library", "list", "--index", u8(file)});
        QCOMPARE(text.code, 0);
        QVERIFY2(text.out.find("    copy: D:/songs/night  versions 12, branches 2\n") != std::string::npos, text.out.c_str());
        QVERIFY2(text.out.find("    copy: E:/backup/night  versions 7, branches 1, interrupted: agent task left running\n") !=
                     std::string::npos, text.out.c_str());
        QVERIFY2(text.out.find("    copy: D:/old\n    copy: E:/old\n") != std::string::npos, text.out.c_str());

        const Out json = runCli({"library", "list", "--index", u8(file), "--json"});
        QCOMPARE(json.code, 0);
        bool sawLocations = false, sawLegacyWithout = false;
        const mg::Json doc = json.json();  // keep the parsed document alive for the loop
        for (const auto& e : doc["entries"].asArray()) {
            if (e["title"].asString() == "Night Drive") {
                QCOMPARE(e["locations"].size(), std::size_t(2));
                QCOMPARE(e["locations"].asArray()[1]["interruptedReason"].asString(), std::string("agent task left running"));
                sawLocations = true;
            } else if (e["title"].asString() == "Old Copies") {
                sawLegacyWithout = !e.contains("locations");
            }
        }
        QVERIFY(sawLocations && sawLegacyWithout);
    }
};

MG_QTEST_GUILESS_MAIN(test_ws_cli_library, TestWsCliLibrary)
#include "test_ws_cli_library.moc"
