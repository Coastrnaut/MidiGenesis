// MG-1294 backlog.cap_0008.ac01_realise_score_offline_without_provid: realising a song to a Standard MIDI File through
// `studio snapshot` in the provider-capable workspace host (midigenesis_ws) makes zero provider contacts, while a fake key,
// recorded consent and a stand-in provider on 127.0.0.1 are all available (specs/1294-mg-1294-privacy-provider-exported-
// midi-or-package-musician-create/contracts/realise-offline-check.md).
//   ac01_mgl      an MGL score file realised to song.mid, twice: playable, byte-identical, every egress delta 0
//   ac01_project  a workspace song's head realised: playable, every egress delta 0
//   ac01_offline  the same without a key and without grants
//   plant_send    a planted route that realises and then sends one request to the stand-in: must FAIL (attempts, connections)
//   plant_refused a planted route whose one attempt the policy refuses: must FAIL (attempts)
// The egress probe is taken around the one realise operation: guarded transport attempts, host-name lookups, network
// objects and connections accepted by the stand-in. Key and consent live only in the work folder (an in-memory key vault
// and MIDIGENESIS_CONSENT_STORE redirected there); the fake key must appear in no output and no file.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QElapsedTimer>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "../../../support/mock_http_server.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "studio_core.h"
#include "studio_host.h"

using mg::Json;
using mgtest::MockHttpServer;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
std::vector<std::string> g_fail;
void fail(const std::string& why) {
    ++g_failures;
    g_fail.push_back(why);
    std::printf("FAIL %s\n", why.c_str());
}
#define EXPECT(cond, what) \
    do {                   \
        if (!(cond)) fail(std::string(what) + " (line " + std::to_string(__LINE__) + ")"); \
    } while (0)

const std::string kFakeKey = "sk-ant-test-fake-1294-" + std::string(40, '7');
fs::path g_root, g_work;
std::string g_allOutput;  // every captured stdout and stderr, scanned for the key at the end

class MemoryVault : public mg::ai::KeyVault {  // never the machine's credential store
public:
    mg::Status put(const std::string& label, const std::string& secret) override {
        keys[label] = secret;
        return mg::okStatus();
    }
    mg::Result<bool> remove(const std::string& label) override { return keys.erase(label) > 0; }
    bool has(const std::string& label) const override { return keys.count(label) > 0; }
    std::map<std::string, std::string> keys;
};

struct Run {
    int exit = -1;
    std::string out, err;
    Json env;
};

// The planted host: the workspace host's own studio host, with the key ring replaced by an in-memory vault.
mg::studio::Host plantedHost(bool withKey, const fs::path& ledgerDir) {
    mg::studio::Host host = mg::wscli::studioHost();
    auto vault = std::make_shared<MemoryVault>();
    if (withKey) vault->keys["claude-1294"] = kFakeKey;
    host.keyRing = [vault, ledgerDir]() -> mg::Result<mg::studio::KeyRingAccess> {
        mg::studio::KeyRingAccess a;
        a.vault = vault;
        a.defaultLedger = (ledgerDir / "ring-ledger.json").string();
        a.readClipboard = []() -> mg::Result<std::string> { return mg::Error{"test.no_clipboard", "no clipboard in this check"}; };
        return a;
    };
    return host;
}

Run studio(const mg::studio::Host& host, std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    std::ostringstream o, e;
    std::istringstream in;
    Run r;
    r.exit = mg::studio::run(args, host, o, e, in);
    r.out = o.str();
    r.err = e.str();
    g_allOutput += r.out + r.err;
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

struct Egress {
    std::uint64_t attempts = 0, lookups = 0, objects = 0;
    int connections = 0;
};
Egress sample(const MockHttpServer& standIn) {
    for (int i = 0; i < 20; ++i) QCoreApplication::processEvents();  // the stand-in counts its connections on this thread
    const auto c = mg::qt::transportCounters();
    return {c.attempts, c.hostLookups, c.networkObjects, standIn.connections};
}

struct Playable {
    bool ok = false;
    std::size_t noteOns = 0;
    std::string why;
};
Playable playable(const fs::path& file, std::int64_t notes, std::int64_t overlapRewrites) {
    Playable p;
    auto bytes = mg::midi::readFileBytes(mg::pathToUtf8(file));
    if (!bytes.ok()) {
        p.why = "unreadable";
        return p;
    }
    auto smf = mg::midi::readSmf(bytes.value());
    if (!smf.ok()) {
        p.why = "readSmf: " + smf.error().code;
        return p;
    }
    if (smf->tracks.empty()) {
        p.why = "no track";
        return p;
    }
    for (const auto& t : smf->tracks) {
        if (t.events.empty() || !(t.events.back().isMeta() && t.events.back().metaType == 0x2F)) {
            p.why = "a track does not end with end-of-track";
            return p;
        }
        for (const auto& e : t.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x90 && e.data.size() >= 2 && e.data[1] > 0) ++p.noteOns;
    }
    if (p.noteOns == 0) {
        p.why = "no note-on";
        return p;
    }
    if (overlapRewrites == 0 && std::int64_t(p.noteOns) != notes) {
        p.why = "note-ons " + std::to_string(p.noteOns) + " != notes " + std::to_string(notes);
        return p;
    }
    if (std::int64_t(p.noteOns) < notes - overlapRewrites) {
        p.why = "too few note-ons";
        return p;
    }
    p.ok = true;
    return p;
}

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool makeProject(const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto opened = mg::ws::openWorkspaceDirectory(mg::pathToUtf8(dir), "realise_offline_check");
    if (!opened.ok() || opened->readOnly) return false;
    const std::string song = mg::pathToUtf8(g_root / "tests/fixtures/r6/main/songs/main-01.mgl");
    auto read = mg::ws::readLegacy(song, *mg::ws::legacyFormatForPath(song), 1);
    if (!read.ok()) return false;
    auto svc = mg::ws::WorkspaceService::create(*opened->store, "realise offline");
    if (!svc.ok()) return false;
    return mg::ws::importLegacy(svc.value(), read.value(), std::nullopt, mg::ws::Actor::user()).ok();
}

// One planted send inside the measured window, on a worker thread (the transport refuses the UI thread). This thread keeps
// serving the stand-in while it waits.
void plantedSend(const QString& url, mg::qt::NetworkSettings net) {
    std::atomic<bool> cancel{false};
    auto fut = std::async(std::launch::async, [url, net, &cancel] {
        mg::qt::GuardedHttpRequest r;
        r.url = url;
        r.network = net;
        r.headers = {{"content-type", "application/json"}};
        r.body = R"({"model":"stand-in","max_tokens":8,"messages":[{"role":"user","content":"hi"}]})";
        r.timeoutMs = 10000;
        return mg::qt::guardedPostJson(r, cancel);
    });
    while (fut.wait_for(std::chrono::milliseconds(5)) != std::future_status::ready) QCoreApplication::processEvents();
    (void)fut.get();
}

struct ModeResult {
    std::string verdict;  // "pass" or "fail: <counters>"
    bool playableOk = false;
    std::string sha;
};

std::string verdictOf(const Egress& a, const Egress& b) {
    std::string moved;
    auto add = [&](bool m, const char* n) {
        if (m) moved += std::string(moved.empty() ? "" : ", ") + n;
    };
    add(b.attempts != a.attempts, "attempts");
    add(b.lookups != a.lookups, "lookups");
    add(b.objects != a.objects, "objects");
    add(b.connections != a.connections, "connections");
    return moved.empty() ? "pass" : "fail: " + moved;
}

// One realise operation (plus, for a planted route, its one send) measured on its own.
ModeResult realise(const std::string& mode, const mg::studio::Host& host, const MockHttpServer& standIn, std::vector<std::string> input,
                   const fs::path& out, const std::function<void()>& planted = {}) {
    std::error_code ec;
    fs::create_directories(out.parent_path(), ec);
    const Egress before = sample(standIn);
    std::vector<std::string> args = {"snapshot"};
    args.insert(args.end(), input.begin(), input.end());
    args.insert(args.end(), {"--out", mg::pathToUtf8(out), "--json"});
    const Run r = studio(host, args);
    if (planted) planted();
    const Egress after = sample(standIn);
    ModeResult m;
    m.verdict = verdictOf(before, after);
    const std::int64_t notes = r.env["result"]["notes"].asInt();
    const std::int64_t rewrites = r.env["result"]["output"]["overlap_rewrites"].asInt();
    const Playable p = playable(out, notes, rewrites);
    m.playableOk = r.exit == 0 && p.ok;
    m.sha = r.env["result"]["output"]["sha256"].asString();
    std::printf("%s exit=%d playable=%s notes=%lld attempts=%llu lookups=%llu objects=%llu connections=%d verdict=%s%s\n", mode.c_str(), r.exit,
                m.playableOk ? "yes" : "no", (long long)notes, (unsigned long long)(after.attempts - before.attempts),
                (unsigned long long)(after.lookups - before.lookups), (unsigned long long)(after.objects - before.objects),
                after.connections - before.connections, m.verdict.c_str(), p.ok ? "" : (" (" + p.why + "; " + r.err.substr(0, 200) + ")").c_str());
    return m;
}

}  // namespace

MG_TEST_MAIN_ARGS(realise_offline_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) {
        std::printf("usage: realise_offline_check <repo-root> <work-dir>\n");
        return 2;
    }
    g_root = fs::path(argv[1]);
    g_work = fs::path(argv[2]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    QElapsedTimer clock;
    clock.start();
    // FR-009: consent is planted only in the work folder.
    const std::string consentFile = mg::pathToUtf8(g_work / "consent-store.json");
#ifdef _WIN32
    _putenv_s(mg::ws::kConsentStoreEnv, consentFile.c_str());
#else
    setenv(mg::ws::kConsentStoreEnv, consentFile.c_str(), 1);
#endif
    const char* nl = std::getenv("MG_NO_LIVE_CALLS");
    EXPECT(nl && std::string(nl) == "1", "MG_NO_LIVE_CALLS=1 is set (FR-005)");

    MockHttpServer standIn;  // listens on 127.0.0.1 and answers like a provider; registered as a planted stand-in
    standIn.body = R"({"id":"msg_1294","type":"message","role":"assistant","content":[{"type":"text","text":"OK"}],"stop_reason":"end_turn","usage":{"input_tokens":5,"output_tokens":1}})";
    const fs::path project = g_work / "song.mgworkspace";
    EXPECT(makeProject(project), "the planted song workspace is made");
    const std::string mgl = mg::pathToUtf8(g_root / "tests/fixtures/r6/main/songs/main-01.mgl");

    const mg::studio::Host withKey = plantedHost(true, g_work);
    const mg::studio::Host noKey = plantedHost(false, g_work);
    // The most tempting set-up: a key in the (planted) ring and consent recorded for the song.
    const Run consent = studio(withKey, {"consent", "record", "--project", mg::pathToUtf8(project), "--scope", "mock", "--i-agree", "--json"});
    EXPECT(consent.exit == 0, "a mock grant is recorded in the planted consent store: " + consent.out.substr(0, 200));

    // ac01_mgl: twice, byte-identical (SC-003).
    const ModeResult a = realise("ac01_mgl", withKey, standIn, {"--input", mgl}, g_work / "ac01_mgl" / "song.mid");
    const ModeResult a2 = realise("ac01_mgl_again", withKey, standIn, {"--input", mgl}, g_work / "ac01_mgl" / "song2.mid");
    EXPECT(a.playableOk && a.verdict == "pass", "ac01_mgl: playable with zero provider contacts");
    EXPECT(a2.playableOk && a2.verdict == "pass", "ac01_mgl again: playable with zero provider contacts");
    EXPECT(readAll(g_work / "ac01_mgl" / "song.mid") == readAll(g_work / "ac01_mgl" / "song2.mid") && !a.sha.empty() && a.sha == a2.sha,
           "ac01_mgl: two realisations are byte-identical");
    // ac01_project: the workspace song's head.
    const ModeResult b = realise("ac01_project", withKey, standIn, {"--project", mg::pathToUtf8(project)}, g_work / "ac01_project" / "song.mid");
    EXPECT(b.playableOk && b.verdict == "pass", "ac01_project: playable with zero provider contacts");
    // ac01_offline: no key, no grants.
    const std::string freshConsent = mg::pathToUtf8(g_work / "consent-empty.json");
#ifdef _WIN32
    _putenv_s(mg::ws::kConsentStoreEnv, freshConsent.c_str());
#else
    setenv(mg::ws::kConsentStoreEnv, freshConsent.c_str(), 1);
#endif
    const ModeResult c = realise("ac01_offline", noKey, standIn, {"--input", mgl}, g_work / "ac01_offline" / "song.mid");
    EXPECT(c.playableOk && c.verdict == "pass", "ac01_offline: playable with zero provider contacts");

    // The planted routes must be caught (FR-004, SC-002).
    mg::qt::NetworkSettings local;
    local.mode = mg::qt::NetworkMode::LocalOnly;
    const ModeResult ps = realise("plant_send", withKey, standIn, {"--input", mgl}, g_work / "plant_send" / "song.mid",
                                  [&] { plantedSend(standIn.url("/v1/messages"), local); });
    EXPECT(ps.playableOk, "plant_send writes a playable file");
    EXPECT(ps.verdict.rfind("fail: attempts", 0) == 0 && ps.verdict.find("connections") != std::string::npos,
           "plant_send is caught naming attempts and connections, got " + ps.verdict);
    mg::qt::NetworkSettings offline;
    offline.mode = mg::qt::NetworkMode::Offline;
    const ModeResult pr = realise("plant_refused", withKey, standIn, {"--input", mgl}, g_work / "plant_refused" / "song.mid",
                                  [&] { plantedSend(QStringLiteral("https://203.0.113.1/v1/messages"), offline); });
    EXPECT(pr.playableOk, "plant_refused writes a playable file");
    EXPECT(pr.verdict == "fail: attempts", "plant_refused is caught naming attempts only, got " + pr.verdict);

    // FR-006: the fake key in no output and no written file.
    EXPECT(g_allOutput.find(kFakeKey.substr(0, 20)) == std::string::npos, "the fake key appears in no command output");
    for (const auto& e : fs::recursive_directory_iterator(g_work, ec)) {
        if (!e.is_regular_file()) continue;
        EXPECT(readAll(e.path()).find(kFakeKey.substr(0, 20)) == std::string::npos, "the fake key appears in no written file: " + e.path().filename().string());
    }
    std::printf("duration_ms=%lld (SC-004: under 120000 on the record platform; reported, not asserted)\n", (long long)clock.elapsed());
    if (g_failures == 0) {
        std::printf("realise_offline_check: OK\n");
        return 0;
    }
    std::printf("realise_offline_check: FAIL %d\n", g_failures);
    return 1;
}
