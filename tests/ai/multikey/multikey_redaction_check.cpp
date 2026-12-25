// MG-871 governance.r6_multikey_redaction: planted fake keys go through the real secure credential store (an isolated
// test prefix, removed afterwards), a scripted rollover, a credit-exhausted refusal whose provider text echoes the key,
// an uncertain request and a combined-cap stop, with the rollover journal in a SQLite song workspace. Then the
// key-ring ledger file, the workspace database file, every journal event, every notice, every failure text, a log of
// all of them and a portable archive export are scanned for every planted key and every 8-character run of one.
// A positive control proves the scanner finds a planted key. No network: the provider is an in-process double.
//   r6_multikey_redaction_check <scratch dir>     prints "r6_multikey_redaction_check: OK" and writes redaction-scan.json
#include "mg_test_main.h"

#include <QScopeGuard>
#include <QCoreApplication>
#include <QUuid>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/key_rollover_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
namespace ai = mg::ai;
namespace ws = mg::ws;
using mg::Json;

namespace {

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

#if !defined(_WIN32)
// Off Windows (docs/lab/macos.md, F3 follow-up): no test may write to a real Keychain or Secret Service, so the planted
// keys go to this in-process test store instead of the platform store. The vault, ring, journal and every scan are the
// same; only the Windows run exercises the real Credential Manager.
class TestMemoryCredentialStore : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString& target) const override {
        const auto it = items_.find(target);
        return it == items_.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    mg::Result<bool> write(const QString& target, const QString& secret) override {
        auto ok = mg::qt::validateApiKey(secret);
        if (!ok.ok()) return ok.error();
        items_[target] = secret;
        return true;
    }
    mg::Result<bool> remove(const QString& target) override { return items_.erase(target) > 0; }
    QString backendName() const override { return "memory (test)"; }

private:
    std::map<QString, QString> items_;
};
#endif

// Hits of every planted key and every 8-character run of one in `text`.
int hits(const std::string& text, const std::vector<std::string>& keys) {
    int n = 0;
    for (const auto& k : keys)
        for (std::size_t i = 0; i + 8 <= k.size(); ++i)
            if (text.find(k.substr(i, 8)) != std::string::npos) ++n;
    return n;
}

// Stands in for the Claude adapter: reads the active key through the ring credential source on every send (as the
// adapter does) and answers from a script. The credit refusal echoes the key it was given, as a hostile provider text.
class AdapterDouble : public ai::ModelProvider {
public:
    AdapterDouble(mg::qt::CredentialSource cred, std::vector<int> script) : cred_(std::move(cred)), script_(std::move(script)) {}
    std::string name() const override { return "claude"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        const auto key = cred_();
        ++calls;
        const int step = script_.at(std::min<std::size_t>(static_cast<std::size_t>(calls - 1), script_.size() - 1));
        ai::StructuredResponse r;
        if (!key) { r.failure = ai::makeFailure(ai::FailureKind::CredentialMissing, "cred.missing", "no key"); return r; }
        if (step == 0) { r.ok = true; r.text = "{}"; r.usage.outputTokens = 900; r.usage.reported = true; return r; }
        if (step == 1) { r.failure = ai::makeFailure(ai::FailureKind::SpendLimit, "http.402", "credit balance too low for key " + key->toStdString(), 402); return r; }
        r.failure = ai::makeFailure(ai::FailureKind::Timeout, "net.timeout", "no answer (key " + key->toStdString() + ")");
        return r;
    }
    int calls = 0;

private:
    mg::qt::CredentialSource cred_;
    std::vector<int> script_;
};

}  // namespace

MG_TEST_MAIN_ARGS(r6_multikey_redaction_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: r6_multikey_redaction_check <scratch dir>\n"); return 2; }
    QCoreApplication app(argc, argv);
    const fs::path dir = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "ledger", ec);
    fs::create_directories(dir / "song", ec);

    // Planted fake keys (never real), under an isolated credential prefix.
    std::vector<std::string> keys;
    for (int i = 0; i < 3; ++i) keys.push_back("sk-ant-test-" + QUuid::createUuid().toString(QUuid::Id128).toStdString() + "-plant" + std::to_string(i));
    const QString prefix = "MidiGenesis/test/" + QUuid::createUuid().toString(QUuid::Id128) + "/ring/";
#if defined(_WIN32)
    auto store = std::make_shared<mg::qt::WindowsCredentialStore>();
#else
    auto store = std::make_shared<TestMemoryCredentialStore>();
#endif
    auto vault = std::make_shared<mg::qt::CredentialKeyVault>(store, prefix);
    const auto cleanUp = qScopeGuard([&] {  // also after a failed check (MG-4741)
        for (const char* label : {"first", "second", "third"}) (void)vault->remove(label);
    });
    int rc = 0;
    {
        // Workspace for the journal.
        auto song = ws::SqliteWorkspaceStore::open(mg::pathToUtf8(dir / "song" / "song.db"));
        CHECK(song.ok());
        std::unique_ptr<ws::SqliteWorkspaceStore> sstore = std::move(song).take();
        CHECK(ws::WorkspaceService::create(*sstore, "Redaction song").ok());

        ai::KeyRingLedger l;
        CHECK(ai::addKey(l, "first", 2'000).ok());  // 0.002 USD cap: the second request rolls over
        CHECK(ai::addKey(l, "second").ok());
        CHECK(ai::addKey(l, "third").ok());
        for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};  // MG-3528
        l.combinedCapMicros = 5'000;  // the sixth request meets the combined cap
        const std::string ledgerPath = mg::pathToUtf8(dir / "ledger" / "keyring-ledger.json");
        ws::IdGenerator ids;
        std::vector<std::string> log;
        auto session = std::make_shared<ai::KeyRingSession>(
            l, [&](const ai::KeyRingLedger& x) { return ai::saveKeyRingLedger(ledgerPath, x); },
            [&](const ai::RolloverRecord& r) { return ws::appendKeyRolloverEvent(*sstore, ids, r, ws::utcNow()); },
            [&](const ai::KeyRingNotice& n) { log.push_back("notice " + n.kind + ": " + n.text); });
        CHECK(vault->put("first", keys[0]).ok() && vault->put("second", keys[1]).ok() && vault->put("third", keys[2]).ok());
        session->setCredentialCheck([vault](const std::string& label) { return vault->has(label); });

        AdapterDouble adapter(mg::qt::makeKeyRingCredentialSource(vault, session), {0, 0, 1, 2, 0});
        ai::PriceTable prices;
        ai::ModelPrice p;
        p.model = "claude-test";
        p.inputPerMTok = 0.0;
        p.outputPerMTok = 1.0;
        CHECK(prices.set(p).ok());
        ai::KeyRolloverProvider ring(adapter, *session, prices);
        ai::StructuredRequest req;
        req.model = "claude-test";
        req.system = "s";
        req.turns.push_back(ai::ChatTurn{"user", "hello", {}, {}});
        req.maxTokens = 1'500;
        std::vector<std::string> outcomes;
        for (int i = 0; i < 6; ++i) {
            auto r = ring.send(req);
            const std::string line = r.ok ? std::string("ok") : r.failure.code + " " + ai::failureKindName(r.failure.kind) + " " + r.failure.message;
            outcomes.push_back(line);
            log.push_back("request " + std::to_string(i) + ": " + line);
        }
        const auto snap = session->snapshot();
        CHECK(snap.rollovers.size() >= 2);  // first -> second (cap), second -> third (credit), then a stop
        bool sawCredit = false, sawStop = false;
        for (const auto& r : snap.rollovers) {
            sawCredit = sawCredit || r.reason == ai::RolloverReason::CreditExhausted;
            sawStop = sawStop || ai::isStopReason(r.reason);
        }
        CHECK(sawCredit && sawStop);
        CHECK(adapter.calls <= 6);

        // Portable archive export of the song workspace.
        ws::ArchiveRequest areq;
        areq.target = mg::pathToUtf8(dir / "song.mgarchive");
        auto ar = ws::exportArchive(*sstore, areq, ws::sqliteStoreOpener());
        CHECK(ar.ok());
        std::string events;
        auto ev = ws::keyRolloverEvents(*sstore);
        CHECK(ev.ok() && ev.value().size() == snap.rollovers.size());
        for (const auto& e : ev.value()) events += e.payload + "\n";
        sstore.reset();

        std::string logText;
        for (const auto& line : log) logText += line + "\n";
        {
            std::ofstream o(dir / "run.log", std::ios::binary);
            o << logText;
        }
        struct Scanned { std::string name; std::string bytes; };
        std::vector<Scanned> scanned{{"keyring-ledger.json", readAll(dir / "ledger" / "keyring-ledger.json")},
                                     {"song.db", readAll(dir / "song" / "song.db")},
                                     {"journal events", events},
                                     {"notices and failure texts (run.log)", readAll(dir / "run.log")},
                                     {"song.mgarchive", readAll(dir / "song.mgarchive")}};
        // Positive control: the scanner must see a planted key.
        CHECK(hits("prefix " + keys[1] + " suffix", keys) > 0);
        Json report = Json::object();
        report["format"] = Json("mg.r6.multikey_redaction_scan/1");
        report["planted_keys"] = Json(static_cast<std::int64_t>(keys.size()));
        report["window"] = Json(8);
        Json files = Json::array();
        int total = 0;
        for (const auto& s : scanned) {
            const int h = hits(s.bytes, keys);
            total += h;
            Json f = Json::object();
            f["name"] = Json(s.name);
            f["bytes"] = Json(static_cast<std::int64_t>(s.bytes.size()));
            f["hits"] = Json(h);
            files.push(f);
            if (h) std::fprintf(stderr, "planted key material found in %s (%d hits)\n", s.name.c_str(), h);
            CHECK(!s.bytes.empty());
        }
        report["scanned"] = files;
        report["total_hits"] = Json(total);
        report["rollovers"] = Json(static_cast<std::int64_t>(snap.rollovers.size()));
        {
            std::ofstream o(dir / "redaction-scan.json", std::ios::binary);
            o << report.dump(2) << "\n";
        }
        if (total != 0) rc = 1;
    }
    // Cleanup: every planted credential is removed and none is left behind.
    for (const char* label : {"first", "second", "third"}) {
        (void)vault->remove(label);
        CHECK(!vault->has(label));
    }
    if (rc) return rc;
    std::printf("r6_multikey_redaction_check: OK\n");
    return 0;
}
