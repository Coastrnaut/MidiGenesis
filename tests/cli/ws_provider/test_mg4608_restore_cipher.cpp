// MG-4608: `midigenesis_ws restore` builds its archive-open report with this platform's transcript cipher, so a transcript
// that opens here is not counted as protected (specs/4608-mg-4608-restore-report-knows-cipher). A song with two exchange
// records, one transcript kept with this platform's cipher and one with a stand-in scheme, copied as a backup folder and as
// an .mgarchive (transcripts carried), each restored into a new folder: the text and JSON counts are 1 protected on Windows
// (2 where the platform cipher is unavailable), and no plain transcript text appears in the output or the restored folder.
// Runs the command line's own entry in process; a mock provider record only, nothing is sent.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/transcript_cipher.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {

const std::string kPhrase = "PLANTED-PHRASE-4608-ORCHARD";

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

// Another scheme (another kind of computer): never opens here.
class StandInCipher : public ws::TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }  // the store keeps only the two known schemes (store.cpp:901)
    Result<std::string> protect(std::string_view p) override {
        std::string out = "SI";
        for (char c : p) out.push_back(static_cast<char>(static_cast<unsigned char>(c) ^ 0x33));
        return out;
    }
    Result<std::string> unprotect(std::string_view) override { return Result<std::string>::fail("transcript.decrypt_failed", "stand-in"); }
};

class MockProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:mg4608"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "answer";
        r.providerName = name();
        r.isMock = true;
        r.model = "mock-model";
        r.requestId = "req_mg4608";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
};

std::int64_t audited(ws::WorkspaceStore& store) {
    MockProvider p;
    ai::StructuredRequest req;
    req.model = "mock-model";
    req.turns.push_back(ai::ChatTurn{"user", "a calm intro", {}, {}});
    req.maxTokens = 32;
    const auto resp = p.send(req);
    auto s = ws::ProviderAuditLog(store).append(ws::auditEntryFromExchange(ws::AuditBinding{"song", "melody", "prof_test"}, p, req, resp,
                                                                         std::nullopt, ws::utcNow()));
    return s.ok() ? s.value() : -1;
}

// Every file under `dir` that holds the planted phrase as plain bytes.
int plainCopies(const fs::path& dir) {
    int n = 0;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec || !it->is_regular_file()) continue;
        std::ifstream f(it->path(), std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (bytes.find(kPhrase) != std::string::npos) ++n;
    }
    return n;
}

}  // namespace

class TestMg4608RestoreCipher : public QObject {
    Q_OBJECT
private slots:
    void restoreCountsOnlyTrulyProtected() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QCOMPARE(runWs({"create", dir, "--title", "Kept answers"}).code, 0);
        const std::string backupRoot = d.filePath("backups").toStdString();
        const std::string archive = d.filePath("song.mgarchive").toStdString();
        auto platform = qt::makePlatformTranscriptCipher();
        QVERIFY(platform);
        const bool opensHere = platform->scheme() != "unavailable";
        std::string backupDir;
        {
            auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
            QVERIFY(store.ok());
            ws::TranscriptVault vault(*store.value());
            QVERIFY(vault.configure(true, 30).ok());
            const std::int64_t a1 = audited(*store.value()), a2 = audited(*store.value());
            QVERIFY(a1 > 0 && a2 > 0);
            StandInCipher standIn;
            if (opensHere) QVERIFY(vault.save(a1, ws::TranscriptText{"asked " + kPhrase, "answered " + kPhrase}, *platform).ok());
            else QVERIFY(vault.save(a1, ws::TranscriptText{"asked " + kPhrase, "answered " + kPhrase}, standIn).ok());
            QVERIFY(vault.save(a2, ws::TranscriptText{"asked " + kPhrase, "answered " + kPhrase}, standIn).ok());
            ws::BackupRequest b;
            b.root = backupRoot;
            b.includeTranscripts = true;
            auto info = ws::createBackup(*store.value(), b, ws::sqliteStoreOpener());
            QVERIFY2(info.ok(), info.ok() ? "" : info.error().message.c_str());
            backupDir = info.value().directory;
            ws::ArchiveRequest a;
            a.target = archive;
            a.transcripts = ws::ArchiveTranscripts::KeepProtected;
            auto ex = ws::exportArchive(*store.value(), a, ws::sqliteStoreOpener());
            QVERIFY2(ex.ok(), ex.ok() ? "" : ex.error().message.c_str());
        }
        const int expected = opensHere ? 1 : 2;
        const std::string line = "protected, cannot be opened here: " + std::to_string(expected);
        int n = 0;
        for (const std::string& source : {backupDir, archive}) {
            const std::string into = d.filePath(QStringLiteral("restored-%1").arg(n)).toStdString();
            const std::string intoJson = d.filePath(QStringLiteral("restored-json-%1").arg(n++)).toStdString();
            const Out text = runWs({"restore", source, "--into", into});
            QVERIFY2(text.code == 0 && text.out.find(line) != std::string::npos, (text.out + text.err).c_str());
            const Out json = runWs({"restore", source, "--into", intoJson, "--json"});
            QCOMPARE(json.code, 0);
            const Json report = json.json()["archive_open_report"];
            QVERIFY2(report["transcripts_unavailable"]["protected_not_openable_here"].asInt() == expected, json.out.c_str());
            // MG-4608 FR-004 (T004): the report prints, logs and writes no transcript text
            QVERIFY(text.out.find(kPhrase) == std::string::npos && text.err.find(kPhrase) == std::string::npos);
            QVERIFY(json.out.find(kPhrase) == std::string::npos && json.err.find(kPhrase) == std::string::npos);
            QCOMPARE(plainCopies(into), 0);
            QCOMPARE(plainCopies(intoJson), 0);
        }
        qInfo("platform cipher %s: %d protected", opensHere ? "opens here" : "unavailable", expected);
    }
};

MG_QTEST_GUILESS_MAIN(mg4608_restore_cipher, TestMg4608RestoreCipher)
#include "test_mg4608_restore_cipher.moc"
