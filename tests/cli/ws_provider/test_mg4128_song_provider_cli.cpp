// MG-4128 AC-2 on the command line: `midigenesis_ws info` and `restore` name the provider a song was made with (kind,
// address, model) and say that the studio checks whether it is set up; a damaged choice is named by its code
// (specs/4128-mg-4128-song-names-missing-provider). Runs the command line's own entry in process; a made-up local
// provider at a loopback address that nothing contacts. Planted: without the reader the lines are missing.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg;

namespace {

struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};

Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

ai::ProfileReference madeUp() {
    ai::ProfileReference r;
    r.kind = ai::ProviderKind::LocalCompatible;
    r.origin = "http://127.0.0.1:1";
    r.model = "made-up-model";
    r.id = ai::deriveProfileId(r.kind, r.origin, r.model);
    return r;
}

// A song folder made by the command line, then the New Song choice stored as its draft.
bool makeSong(const std::string& dir, const std::string& stored) {
    if (runWs({"create", dir, "--title", "Made elsewhere"}).code != 0) return false;
    auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
    if (!store.ok()) return false;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return false;
    return ws::saveDraft(svc.value(), "main", composer::kProviderDraftKey, stored).ok();
}

bool names(const std::string& text, const ai::ProfileReference& r) {
    return text.find("local-compatible") != std::string::npos && text.find(r.origin) != std::string::npos &&
           text.find(r.model) != std::string::npos && text.find("the studio says") != std::string::npos;
}

}  // namespace

class TestMg4128SongProviderCli : public QObject {
    Q_OBJECT
private slots:
    void infoAndRestoreNameProvider() {
        QTemporaryDir d;
        const ai::ProfileReference ref = madeUp();
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir, composer::providerChoiceText(ref)));

        const Out info = runWs({"info", dir});
        QCOMPARE(info.code, 0);
        QVERIFY2(info.out.find("provider  Recorded provider: ") != std::string::npos && names(info.out, ref), info.out.c_str());
        const Out infoJson = runWs({"info", dir, "--json"});
        QCOMPARE(infoJson.code, 0);
        const Json rp = infoJson.json()["recorded_provider"];
        QCOMPARE(rp["state"].asString(), std::string("recorded"));
        QCOMPARE(rp["origin"].asString(), ref.origin);
        QCOMPARE(rp["model"].asString(), ref.model);
        QCOMPARE(rp["id"].asString(), ref.id);

        const std::string archive = d.filePath("song.mgarchive").toStdString();
        QCOMPARE(runWs({"export", dir, "--out", archive}).code, 0);
        const Out restored = runWs({"restore", archive, "--into", d.filePath("received").toStdString()});
        QCOMPARE(restored.code, 0);
        QVERIFY2(names(restored.out, ref), restored.out.c_str());
        const Out restoredJson = runWs({"restore", archive, "--into", d.filePath("received2").toStdString(), "--json"});
        QCOMPARE(restoredJson.code, 0);
        QCOMPARE(restoredJson.json()["recorded_provider"]["model"].asString(), ref.model);
    }

    void damagedAndAbsent() {
        QTemporaryDir d;
        const std::string damaged = d.filePath("damaged").toStdString();
        QVERIFY(makeSong(damaged, "{\"schema\":"));
        const Out info = runWs({"info", damaged});
        QCOMPARE(info.code, 0);
        QVERIFY2(info.out.find("cannot be read (composer.provider.json)") != std::string::npos, info.out.c_str());
        QVERIFY(info.out.find("{\"schema\":") == std::string::npos);
        // a song without a choice says nothing about a provider
        const std::string plain = d.filePath("plain").toStdString();
        QCOMPARE(runWs({"create", plain, "--title", "Plain"}).code, 0);
        const Out none = runWs({"info", plain});
        QCOMPARE(none.code, 0);
        QVERIFY(none.out.find("provider  ") == std::string::npos);
        QVERIFY(runWs({"info", plain, "--json"}).json()["recorded_provider"].isNull());
    }
};

MG_QTEST_GUILESS_MAIN(mg4128_song_provider_cli, TestMg4128SongProviderCli)
#include "test_mg4128_song_provider_cli.moc"
