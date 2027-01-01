// MG-4737: `midigenesis_ws promote` on real song folders, text and JSON, preview and --apply: it names what changed in the song since the
// draft and the newer notes that would go; an unchanged song is silent. MG-4929: `midigenesis_ws merge` names those notes too.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <functional>
#include <sstream>

#include "../core_standalone/changed_song_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg;
using changed_song::Case;

namespace {
struct Folder {
    QTemporaryDir place;
    std::string dir, token;
    ws::SavedCandidate draft;
    std::uint64_t version = 0;

    explicit Folder(Case which) : dir(place.filePath("song").toStdString()) {
        std::filesystem::create_directories(dir);
        auto opened = ws::openWorkspaceDirectory(dir, "test-mg4737").take();  // closes again at the end of this block
        auto s = ws::WorkspaceService::create(*opened.store, "Changed song").take();
        version = changed_song::before(s, which);
        draft = ws::saveCandidate(s, s.snapshot("main").value(), "assistant/bass", changed_song::draft(which), "bass_specialist", "another bass").value();
        changed_song::after(s, which);
        token = s.snapshot("main").value().token.str();
    }
    // MG-4929: with the branch "idea" instead of a candidate.
    explicit Folder(bool old) : dir(place.filePath("song").toStdString()) {
        std::filesystem::create_directories(dir);
        auto opened = ws::openWorkspaceDirectory(dir, "test-mg4929").take();
        auto s = ws::WorkspaceService::create(*opened.store, "Changed song").take();
        version = changed_song::beforeMerge(s, old);
        token = s.snapshot("main").value().token.str();
    }
    std::string promote(bool json, bool apply) const {
        return run({"promote", dir, "--candidate", draft.revision.str(), "--hash", draft.hash, "--into", "main"}, json, apply);
    }
    std::string merge(bool json, bool apply) const { return run({"merge", dir, "--from", "idea", "--into", "main"}, json, apply); }

private:
    std::string run(std::vector<std::string> args, bool json, bool apply) const {
        if (json) args.push_back("--json");
        if (apply) args.insert(args.end(), {"--base", token, "--apply"});
        std::ostringstream out, err;
        std::istringstream in;
        const int code = wscli::run(args, out, err, in);
        return code == 0 ? out.str() : "exit " + std::to_string(code) + ": " + err.str();
    }
};
}  // namespace

class TestMg4737WsPromote : public QObject {
    Q_OBJECT
private slots:
    void names_data() {
        QTest::addColumn<bool>("json");
        QTest::addColumn<bool>("apply");
        QTest::newRow("text preview") << false << false;
        QTest::newRow("text apply") << false << true;
        QTest::newRow("json preview") << true << false;
        QTest::newRow("json apply") << true << true;
    }
    void merges_data() { names_data(); }
    void merges() {
        QFETCH(bool, json);
        QFETCH(bool, apply);
        const Folder song(true);
        const std::string out = song.merge(json, apply), words = changed_song::newerNotesOfMerge(song.version);
        const bool told = json ? Json::parse(out).value()["changed_since_draft"].asString() == words : out.find(words + "\n") != std::string::npos;
        QVERIFY2(told, out.c_str());
        const std::string quiet = Folder(false).merge(json, apply);
        QVERIFY2(quiet.rfind("exit ", 0) != 0 && changed_song::silent(quiet), quiet.c_str());
        if (json) QVERIFY(changed_song::silent(Json::parse(quiet).value()));
    }
    void names() {
        QFETCH(bool, json);
        QFETCH(bool, apply);
        const auto told = [&](Case which, const std::function<std::string(const Folder&)>& want) {
            const Folder song(which);
            const std::string out = song.promote(json, apply), words = want(song);
            const std::string got = json ? Json::parse(out).value()["changed_since_draft"].asString() : out;
            return json ? got == words : got.find(words + "\n") != std::string::npos;
        };
        QVERIFY(told(Case::Moved, [](const Folder&) { return changed_song::kMoved; }));  // MG-4967
        QVERIFY(told(Case::Changed, [](const Folder&) { return changed_song::kChords + " " + changed_song::kPlan; }));
        for (const Case which : {Case::NewerNotes, Case::ChangedBack}) QVERIFY(told(which, [](const Folder& f) { return changed_song::newerNotes(f.version); }));
        const std::string quiet = Folder(Case::Unchanged).promote(json, apply);
        QVERIFY2(quiet.rfind("exit ", 0) != 0 && changed_song::silent(quiet), quiet.c_str());
        if (json) QVERIFY(changed_song::silent(Json::parse(quiet).value()));
    }
};

MG_QTEST_MAIN(test_mg4737_ws_promote, TestMg4737WsPromote)
#include "test_mg4737_ws_promote.moc"
