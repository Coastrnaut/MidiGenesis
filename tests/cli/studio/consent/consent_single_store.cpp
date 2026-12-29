// MG-896: one consent store for the studio CLI and the studio window (cli.r6_consent_single_store).
//   r6_consent_single_store <mode> <provider fixtures dir> <scratch dir>
// Modes: store (file rules), concurrent (parallel recorders, stale lock), path (location order), cross (CLI <-> window),
// migrate (version 1 rows and legacy settings keys), narrow (no widening across songs or models), all (every mode so far).
// MG-4201, on its own: many (`many <fixtures> <scratch> [rounds]`, default 2): 8 programs at once in every round, each
// recording consent for two songs, all in ONE store file; at the end the store holds every consent that was recorded.
// With `studio-wait` after the rounds the programs wait for the store as the studio does (the default options), else 20 seconds.
// `shared <store file> <meeting folder> <programs>` is one of those programs; it uses the store as it finds it.
// Offline: in-process mock provider only, in-memory songs, a scratch store file; never the person's real store.
// Prints "r6_consent_single_store: OK <mode>" on success.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QProcess>
#include <QSettings>
#include <QString>
#include <QStringList>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"
#include "../../../support/short_path.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

struct Projects {
    std::map<std::string, std::shared_ptr<ws::MemoryWorkspaceStore>> stores;
};

st::Host testHost(const std::shared_ptr<Projects>& projects) {
    st::Host h;
    h.program = "r6_consent_single_store";
    h.openProject = [projects](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        auto& s = projects->stores[dir];
        if (!s) {
            s = std::make_shared<ws::MemoryWorkspaceStore>();
            auto created = ws::WorkspaceService::create(*s, "consent check");
            if (!created.ok()) return created.error();
        }
        st::ProjectAccess a;
        a.store = s;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

RunOut runStudio(std::vector<std::string> args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    args.push_back("--json");
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
    return r;
}

std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 600) + " " + r.err.substr(0, 300); }

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream o(p, std::ios::binary);
    o << s;
}

void setEnv(const char* name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    setenv(name, value.c_str(), 1);
#endif
}

ws::UtcTime at(const char* text) { return ws::parseUtc(text).value(); }

// The song the host serves for a project name.
ws::WorkspaceService songOf(const std::shared_ptr<Projects>& projects, const std::string& name) {
    return ws::WorkspaceService::open(*projects->stores.at(name)).take();
}

bool recorded(const RunOut& show, const std::string& scope) {
    for (const auto& c : show.result()["consents"].asArray())
        if (c["scope"].asString() == scope) return c["recorded"].asBool();
    return false;
}

mg::qt::ConsentRequest request(const QString& model) {
    mg::qt::ConsentRequest r;
    r.providerName = "claude@api.anthropic.com";
    r.destination = "https://api.anthropic.com:443";
    r.model = model;
    return r;
}

// A fresh scratch folder per mode; the CLI store comes from MIDIGENESIS_CONSENT_STORE (set here to a scratch file).
fs::path freshDir(const fs::path& scratch, const std::string& mode) {
    const fs::path d = scratch / mode;
    std::error_code ec;
    fs::remove_all(d, ec);
    fs::create_directories(d);
    return d;
}

// ---------------- store ----------------
int modeStore(const fs::path&, const fs::path& scratch) {
    const fs::path d = freshDir(scratch, "store");
    ws::ConsentStoreFile store(d / "consent-store.json");
    CHECK(store.load().ok() && store.load().value().grants.empty());  // missing file: empty store, no grant
    CHECK(store.recordProvider("p", "https://h:443", "m1", "studio", at("2026-12-06T10:00:00.000Z")).ok());
    CHECK(store.recordProvider("a", "https://h:443", "m1", "studio", at("2026-12-06T10:00:01.000Z")).ok());
    auto pg = store.providerGrants();
    CHECK(pg.ok() && pg.value().size() == 2 && pg.value()[0].provider == "a");  // sorted
    // Only data-model fields: no secret, prompt or path.
    const Json file = Json::parse(readFile(store.path())).value();
    CHECK(file["schema"].asString() == ws::kConsentStoreSchema);
    for (const auto& g : file["grants"].asArray())
        for (const auto& [k, v] : g.asObject())
            CHECK_MSG(k == "kind" || k == "provider" || k == "destination" || k == "model" || k == "project" || k == "anchor" ||
                          k == "scope" || k == "actor" || k == "recorded_at" || k == "source" || k == "text_version",
                      k);
    // MG-1196: a grant under an earlier text does not cover a later one until it is given again.
    CHECK(store.findProvider("p", "https://h:443", "m1").value().has_value());
    CHECK(!store.findProvider("p", "https://h:443", "m1", ws::kConsentTextVersion + 1).value().has_value());
    {
        ws::ConsentStoreFile v(d / "version-store.json");
        CHECK(v.recordProvider("p", "http://127.0.0.1:1", "m", "studio", at("2026-12-06T10:00:00.000Z"), "recorded", {}, 2).ok());
        CHECK(v.findProvider("p", "http://127.0.0.1:1", "m", 2).value().has_value() && v.findProvider("p", "http://127.0.0.1:1", "m", 1).value().has_value());
        CHECK(!v.findProvider("p", "http://127.0.0.1:1", "m", ws::kLocalConsentTextVersion).value().has_value());  // MG-2528: the longer text
        CHECK(Json::parse(readFile(v.path())).value()["grants"].asArray()[0]["text_version"].asInt() == 2);
        CHECK(v.revokeProvider("p", "http://127.0.0.1:1", "m").ok() && v.providerGrants().value().empty());
    }
    // A grant with an invalid field is ignored.
    Json bad = file;
    Json g = Json::object();
    g["kind"] = "provider";
    g["provider"] = "x";
    g["destination"] = "https://x:443";
    g["model"] = "m";
    g["actor"] = "somebody";
    g["recorded_at"] = "2026-12-06T10:00:00.000Z";
    g["source"] = "recorded";
    bad["grants"].push(g);
    writeFile(store.path(), bad.dump());
    CHECK(!store.findProvider("x", "https://x:443", "m").value().has_value());
    // A damaged store: no grant, record refused, file untouched.
    writeFile(store.path(), "{not json");
    CHECK(!store.findProvider("p", "https://h:443", "m1").ok());
    auto rec = store.recordProvider("q", "https://h:443", "m", "studio", at("2026-12-06T10:00:02.000Z"));
    CHECK(!rec.ok() && rec.error().code == "ws.consent.store_damaged");
    CHECK(readFile(store.path()) == "{not json");
    writeFile(store.path(), R"({"schema":"mg.consent.store/0","grants":[],"imports":[]})");
    CHECK(!store.providerGrants().ok());
    std::printf("r6_consent_single_store: OK store\n");
    return 0;
}

// ---------------- concurrent ----------------
int modeConcurrent(const fs::path&, const fs::path& scratch) {
    const fs::path d = freshDir(scratch, "concurrent");
    const fs::path path = d / "consent-store.json";
    std::vector<std::thread> threads;
    std::vector<int> failures(2, 0);
    for (int t = 0; t < 2; ++t)
        threads.emplace_back([&, t] {
            ws::ConsentStoreFile store(path, ws::ConsentStoreOptions{std::chrono::milliseconds(20000)});
            for (int i = 0; i < 20; ++i)
                if (!store.recordProvider("p" + std::to_string(t), "https://h:443", "m" + std::to_string(i), "studio", ws::utcNow()).ok())
                    ++failures[t];
        });
    for (auto& th : threads) th.join();
    CHECK(failures[0] == 0 && failures[1] == 0);
    ws::ConsentStoreFile store(path);
    CHECK_MSG(store.providerGrants().value().size() == 40, std::to_string(store.providerGrants().value().size()));
    // Two recorders of song grants on two songs at once (SC-005): both grants stay.
    {
        ws::MemoryWorkspaceStore s1, s2;
        auto song1 = ws::WorkspaceService::create(s1, "one").take();
        auto song2 = ws::WorkspaceService::create(s2, "two").take();
        std::vector<int> songFailures(2, 0);
        std::vector<std::string> songErrors(2);  // the first refusal of each recorder, printed when it fails
        std::vector<std::thread> recorders;
        ws::WorkspaceService* songs[2] = {&song1, &song2};
        for (int t = 0; t < 2; ++t)
            recorders.emplace_back([&, t] {
                ws::ConsentStoreFile store(path, ws::ConsentStoreOptions{std::chrono::milliseconds(20000)});
                for (int i = 0; i < 10; ++i)
                    if (auto st = ws::recordSongConsent(store, *songs[t], i % 2 ? "replay" : "mock", "cli", ws::utcNow()); !st.ok()) {
                        if (songFailures[t]++ == 0) songErrors[t] = "song " + std::to_string(t + 1) + " call " + std::to_string(i + 1) + ": " + st.error().code + " " + st.error().message;
                    }
            });
        for (auto& th : recorders) th.join();
        for (const auto& e : songErrors)
            if (!e.empty()) std::fprintf(stderr, "r6_consent_single_store: %s\n", e.c_str());
        CHECK(songFailures[0] == 0 && songFailures[1] == 0);
        ws::ConsentStoreFile check(path);
        for (auto* sg : songs)
            for (const char* sc : {"mock", "replay"}) CHECK(ws::findSongConsent(check, *sg, sc, false, ws::utcNow()).value().has_value());
    }
    // A busy lock: bounded wait, nothing written.
    fs::path lock = path;
    lock += ".lock";
    writeFile(lock, "1\n");
    ws::ConsentStoreFile quick(path, ws::ConsentStoreOptions{std::chrono::milliseconds(100)});
    auto busy = quick.recordProvider("late", "https://h:443", "m", "studio", ws::utcNow());
    CHECK(!busy.ok() && busy.error().code == "ws.consent.store_busy");
    CHECK(quick.providerGrants().value().size() == 40);
    // A stale lock (writer killed) is removed.
    fs::last_write_time(lock, fs::file_time_type::clock::now() - std::chrono::minutes(5));
    CHECK(quick.recordProvider("late", "https://h:443", "m", "studio", ws::utcNow()).ok());
    CHECK(!fs::exists(lock));
    std::printf("r6_consent_single_store: OK concurrent\n");
    return 0;
}

// ---------------- many programs, one store (MG-4201) ----------------
constexpr int kPrograms = 8;

// One program: it waits until all programs of the round are there, so that they write at the same moment, then records
// consent for two songs at once, ten times each (the load of modeConcurrent). It prints one line per consent that the
// store said is recorded, one line per consent that every call refused ("not recorded: "), and one line per refusal with
// the time that call took.
int modeShared(const fs::path& storePath, const fs::path& meeting, int programs, const ws::ConsentStoreOptions& wait) {
    ws::MemoryWorkspaceStore stores[2];
    std::vector<ws::WorkspaceService> songs;
    for (auto& s : stores) songs.push_back(ws::WorkspaceService::create(s, "shared store").take());
    writeFile(meeting / songs[0].info().id.str(), "here\n");
    const auto giveUp = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    for (;;) {
        std::error_code ec;
        int here = 0;
        for (fs::directory_iterator it(meeting, ec), end; !ec && it != end; it.increment(ec)) ++here;
        if (here >= programs) break;
        if (std::chrono::steady_clock::now() > giveUp) {
            std::printf("refused: only %d of %d programs came within 60 seconds\n", here, programs);
            return 1;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    const char* const scopes[2] = {"mock", "replay"};
    std::vector<std::string> refusals[2];
    bool kept[2][2] = {{false, false}, {false, false}};
    std::vector<std::thread> recorders;
    for (int t = 0; t < 2; ++t)
        recorders.emplace_back([&, t] {
            ws::ConsentStoreFile store(storePath, wait);
            for (int i = 0; i < 10; ++i) {
                const auto start = std::chrono::steady_clock::now();
                const auto done = ws::recordSongConsent(store, songs[static_cast<std::size_t>(t)], scopes[i % 2], "cli", ws::utcNow());
                const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
                if (done.ok()) kept[t][i % 2] = true;
                else refusals[t].push_back("song " + std::to_string(t + 1) + " call " + std::to_string(i + 1) + ": " + done.error().code + " " + done.error().message +
                                           " (after " + std::to_string(ms) + " ms)");
            }
        });
    for (auto& th : recorders) th.join();
    bool refused = false;
    for (int t = 0; t < 2; ++t) {
        for (const auto& line : refusals[t]) {
            std::printf("refused: %s\n", line.c_str());
            refused = true;
        }
        auto& song = songs[static_cast<std::size_t>(t)];
        for (int k = 0; k < 2; ++k)  // a consent that every call refused is named too: the store must not hold it
            std::printf("%s: %s %s %s\n", kept[t][k] ? "recorded" : "not recorded", song.info().id.str().c_str(),
                        ws::songConsentAnchor(song).value().value_or(std::string()).c_str(), scopes[k]);
    }
    return refused ? 1 : 0;
}

// The wait of the studio and the command line (the default ConsentStoreOptions, 5000 ms in the plan of MG-4201), written
// out here so that a shorter default can't make a quick "busy" look like a whole wait.
constexpr long long kStudioLockWaitMs = 5000;

// With the studio's wait, a program that met a busy lock after the whole wait is an honest refusal ("nothing was written"),
// not a fault of MG-4201, whose subject is a read that meets a write (ws.consent.store_io). Such a run is counted and
// printed, and passes only when every refusal of the program is ws.consent.store_busy after at least kStudioLockWaitMs, and
// no consent that it didn't record is in the store. Any other refusal, a quicker "busy", a program that didn't end or a lost
// consent fails. With the 20-second wait every refusal fails, as before.
int modeMany(const fs::path& scratch, int rounds, bool studioWait) {
    const fs::path d = freshDir(scratch, studioWait ? "many-studio-wait" : "many");
    const fs::path storePath = d / "consent-store.json";  // one file for every program of every round
    std::set<std::string> recordedLines, notRecordedLines;
    int refusedRuns = 0, refusedRounds = 0;
    int busyRuns = 0, busyCalls = 0, busyEarly = 0, ioRefusals = 0, otherRefusals = 0;
    for (int round = 1; round <= rounds; ++round) {
        const fs::path meeting = d / ("round-" + std::to_string(round));
        fs::create_directories(meeting);
        std::vector<std::unique_ptr<QProcess>> programs;
        for (int p = 0; p < kPrograms; ++p) {
            programs.push_back(std::make_unique<QProcess>());
            programs.back()->setProcessChannelMode(QProcess::MergedChannels);
            programs.back()->start(QCoreApplication::applicationFilePath(),
                                   QStringList{"r6_consent_single_store", "shared", QString::fromStdString(mg::pathToUtf8(storePath)),
                                               QString::fromStdString(mg::pathToUtf8(meeting)), QString::number(kPrograms)} +
                                       (studioWait ? QStringList{"studio-wait"} : QStringList{}));
        }
        int refusedHere = 0;
        for (int p = 0; p < kPrograms; ++p) {
            QProcess& program = *programs[static_cast<std::size_t>(p)];
            const bool ended = program.waitForFinished(180000);
            if (!ended) {
                program.kill();
                program.waitForFinished(5000);
            }
            std::istringstream lines(program.readAll().toStdString());
            int busyHere = 0, faultsHere = 0;
            for (std::string line; std::getline(lines, line);) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.rfind("recorded: ", 0) == 0) {
                    recordedLines.insert(line);
                    continue;
                }
                if (line.rfind("not recorded: ", 0) == 0) {
                    notRecordedLines.insert("recorded: " + line.substr(14));  // in the form of the store's lines
                    continue;
                }
                std::fprintf(stderr, "round %d program %d: %s\n", round, p + 1, line.c_str());
                if (line.rfind("refused: ", 0) != 0) continue;
                const auto at = line.find(": ws.consent.");
                const std::string code = at == std::string::npos ? std::string() : line.substr(at + 2, line.find(' ', at + 2) - (at + 2));
                long long ms = -1;
                const auto after = line.rfind(" (after ");
                if (after != std::string::npos) ms = std::atoll(line.c_str() + after + 8);
                if (code == "ws.consent.store_busy") {
                    ++busyCalls;
                    if (ms >= kStudioLockWaitMs) ++busyHere;
                    else {
                        ++busyEarly;
                        ++faultsHere;
                    }
                } else {
                    ++(code == "ws.consent.store_io" ? ioRefusals : otherRefusals);
                    ++faultsHere;
                }
            }
            const bool refusedRun = !ended || program.exitStatus() != QProcess::NormalExit || program.exitCode() != 0;
            const bool honestBusy = studioWait && ended && program.exitStatus() == QProcess::NormalExit && program.exitCode() == 1 &&
                                    busyHere > 0 && faultsHere == 0;
            if (honestBusy) ++busyRuns;
            else if (refusedRun) ++refusedHere;
        }
        refusedRuns += refusedHere;
        refusedRounds += refusedHere > 0 ? 1 : 0;
    }
    std::set<std::string> inStore;
    ws::ConsentStoreFile store(storePath);
    auto all = store.load();
    CHECK_MSG(all.ok(), all.ok() ? std::string() : all.error().code + " " + all.error().message);
    for (const auto& g : all.value().grants) inStore.insert("recorded: " + g.project + " " + g.anchor + " " + g.scope);
    int lost = 0;
    for (const auto& line : recordedLines)
        if (!inStore.count(line)) {
            std::fprintf(stderr, "not in the store, %s\n", line.c_str());
            ++lost;
        }
    int notRecordedInStore = 0;
    for (const auto& line : notRecordedLines)
        if (inStore.count(line)) {
            std::fprintf(stderr, "refused, but in the store, %s\n", line.c_str());
            ++notRecordedInStore;
        }
    std::printf("many: %d rounds of %d programs, %d runs with a refusal in %d rounds; %d consents recorded, %d of them not in the store\n", rounds,
                kPrograms, refusedRuns, refusedRounds, static_cast<int>(recordedLines.size()), lost);
    std::printf("many: %d runs refused only by a busy lock after the whole wait of %lld ms (%d calls, %d consents not recorded, %d of them in "
                "the store); %d busy refusals before the wait, %d ws.consent.store_io refusals, %d other refusals\n",
                busyRuns, kStudioLockWaitMs, busyCalls, static_cast<int>(notRecordedLines.size()), notRecordedInStore, busyEarly,
                ioRefusals, otherRefusals);
    CHECK(refusedRuns == 0);
    CHECK(busyEarly == 0);  // planted-4201-short-wait.patch: a "busy" after 1 ms instead of the studio's wait
    CHECK(ioRefusals == 0);
    CHECK(lost == 0);
    CHECK(notRecordedInStore == 0);
    CHECK(studioWait || (busyRuns == 0 && notRecordedLines.empty()));  // the 20-second wait: no refusal at all
    CHECK(static_cast<int>(recordedLines.size() + notRecordedLines.size()) == rounds * kPrograms * 2 * 2);  // two songs, two scopes per program
    CHECK(inStore == recordedLines);
    std::printf("r6_consent_single_store: OK many\n");
    return 0;
}

// ---------------- path ----------------
int modePath(const fs::path&, const fs::path& scratch) {
    const fs::path d = freshDir(scratch, "path");
    const std::string env = (d / "env-store.json").generic_string();
    setEnv(ws::kConsentStoreEnv, env);
    CHECK(ws::resolveConsentStorePath() == mg::pathFromUtf8(env));
    CHECK(ws::resolveConsentStorePath((d / "settings.ini").generic_string()) == d / ws::kConsentStoreFileName);
    setEnv(ws::kConsentStoreEnv, "");
    const fs::path def = ws::resolveConsentStorePath();
    CHECK_MSG(def.filename() == ws::kConsentStoreFileName && def.parent_path().filename() == "MidiGenesis", mg::pathToUtf8(def));
    std::printf("r6_consent_single_store: OK path\n");
    return 0;
}

// ---------------- cross ----------------
int modeCross(const fs::path&, const fs::path& scratch) {
    const fs::path d = freshDir(scratch, "cross");
    const fs::path storePath = d / "consent-store.json";
    setEnv(ws::kConsentStoreEnv, mg::pathToUtf8(storePath));
    const QString settings = QString::fromStdWString((d / "settings.ini").wstring());  // its store is consent-store.json beside it
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);

    // CLI -> window.
    auto rec = runStudio({"studio", "consent", "record", "--project", "a", "--scope", "mock", "--i-agree"}, host);
    CHECK_MSG(rec.code == 0, describe(rec));
    auto song = songOf(projects, "a");
    mg::qt::ConsentStore window(settings);
    CHECK(window.storePath() == QString::fromStdWString(storePath.wstring()));
    CHECK(window.songGrantInMemory(song, "mock"));
    CHECK(!window.songGrantInMemory(song, "replay"));
    // MG-4218: the folder form needs the folder; without it there is no grant (planted: an optional folder matched as before).
    CHECK(!window.songGrant(song, "mock", QString()) && window.lastError() == QStringLiteral("ws.consent.place_required"));
    // A folder that holds no song database has no place either: no grant, although this song has one without a place.
    fs::create_directories(d / "no-database");
    CHECK(!window.songGrant(song, "mock", QString::fromStdWString((d / "no-database").wstring())) &&
          window.lastError() == QStringLiteral("ws.consent.place_required"));
    // The song holds the anchor only, never a consent row.
    CHECK(song.viewPreference(ws::kSongConsentScope, ws::kSongConsentAnchorKey).value().has_value());
    CHECK(!song.viewPreference(ws::kSongConsentScope, "mock").value().has_value());

    // Window -> CLI: a persistent grant is listed; a session grant is not.
    window.grant(request("opus"), mg::qt::ConsentScope::Persistent);
    window.grant(request("sonnet"), mg::qt::ConsentScope::Session);
    auto show = runStudio({"studio", "consent", "show", "--project", "a"}, host);
    CHECK_MSG(show.code == 0 && recorded(show, "mock") && !recorded(show, "replay"), describe(show));
    const auto& pg = show.result()["provider_grants"].asArray();
    CHECK_MSG(pg.size() == 1 && pg[0]["model"].asString() == "opus" && pg[0]["actor"].asString() == "studio", describe(show));
    // A second window on the same store sees the persistent grant, not the session one.
    mg::qt::ConsentStore other(settings);
    CHECK(other.grantFor(request("opus")) == mg::qt::ConsentScope::Persistent);
    CHECK(other.grantFor(request("sonnet")) == mg::qt::ConsentScope::None);
    // Revoke in the window: gone for the CLI too.
    other.revoke(request("opus"));
    auto after = runStudio({"studio", "consent", "show", "--project", "a"}, host);
    CHECK_MSG(after.result()["provider_grants"].asArray().empty(), describe(after));
    // Dry run records nothing.
    auto dry = runStudio({"studio", "consent", "record", "--project", "a", "--scope", "replay", "--i-agree", "--dry-run"}, host);
    CHECK_MSG(dry.code == 0, describe(dry));
    CHECK(!window.songGrantInMemory(song, "replay"));
    std::printf("r6_consent_single_store: OK cross\n");
    return 0;
}

// ---------------- migrate ----------------
int modeMigrate(const fs::path&, const fs::path& scratch) {
    const fs::path d = freshDir(scratch, "migrate");
    setEnv(ws::kConsentStoreEnv, mg::pathToUtf8(d / "consent-store.json"));
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);

    // A version 1 replay row of an older build.
    CHECK(runStudio({"studio", "consent", "show", "--project", "legacy"}, host).code == 0);  // creates the song
    auto song = songOf(projects, "legacy");
    Json row = Json::object();
    row["format"] = ws::kLegacySongConsentFormat;
    row["version"] = 1;
    row["scope"] = "replay";
    row["flag"] = "--i-agree";
    row["actor"] = "cli";
    row["recorded_at"] = "2026-12-01T08:00:00.000Z";
    CHECK(song.setViewPreference(ws::kSongConsentScope, "replay", row.dump()).ok());
    // A damaged mock row (no --i-agree) of the same song.
    Json damaged = row;
    damaged["scope"] = "mock";
    damaged["flag"] = "--yes";
    CHECK(song.setViewPreference(ws::kSongConsentScope, "mock", damaged.dump()).ok());

    auto show = runStudio({"studio", "consent", "show", "--project", "legacy"}, host);
    CHECK_MSG(show.code == 0 && recorded(show, "replay") && !recorded(show, "mock"), describe(show));
    for (const auto& c : show.result()["consents"].asArray())
        if (c["scope"].asString() == "replay") CHECK(c["recorded_at"].asString() == "2026-12-01T08:00:00.000Z" && c["actor"].asString() == "cli");
    CHECK(song.viewPreference(ws::kSongConsentScope, "replay").value().has_value());  // the row stays
    ws::ConsentStoreFile store(ws::resolveConsentStorePath());
    auto snap = store.load().value();
    CHECK(snap.grants.size() == 1 && snap.grants[0].source == "imported" && snap.imports.size() == 1);
    // Read again: imported once only.
    CHECK(runStudio({"studio", "consent", "show", "--project", "legacy"}, host).code == 0);
    CHECK(store.load().value().imports.size() == 1 && store.load().value().grants.size() == 1);
    // Revoked (all): the row is not imported again.
    CHECK(store.revokeAll().ok());
    auto revoked = runStudio({"studio", "consent", "show", "--project", "legacy"}, host);
    CHECK_MSG(!recorded(revoked, "replay"), describe(revoked));
    // A planted song without consent rows stays without consent.
    auto none = runStudio({"studio", "consent", "show", "--project", "planted"}, host);
    CHECK_MSG(none.code == 0 && !recorded(none, "mock") && !recorded(none, "replay"), describe(none));
    CHECK(!songOf(projects, "planted").viewPreference(ws::kSongConsentScope, ws::kSongConsentAnchorKey).value().has_value());

    // Legacy settings key of the window: imported once (actor studio), key kept until revoke.
    // In a folder of its own: "revoke all" above holds for every older consent of its folder (MG-4365, next step).
    const fs::path own = freshDir(scratch, "migrate_window");
    const fs::path ini = own / "window.ini";
    const QString legacyValue = "claude@api.anthropic.com|https://api.anthropic.com:443|opus";
    const QString legacyKey = "consent/" + QString::fromLatin1(QCryptographicHash::hash(legacyValue.toUtf8(), QCryptographicHash::Sha256).toHex().left(32));
    {
        QSettings s(QString::fromStdWString(ini.wstring()), QSettings::IniFormat);
        s.setValue(legacyKey, legacyValue);
        s.setValue("consent/0123456789abcdef0123456789abcdef", "damaged-without-parts");
        s.sync();
    }
    {
        mg::qt::ConsentStore window(QString::fromStdWString(ini.wstring()));
        // The old window's consent was given under the first consent text: it holds for that text, not for a newer one.
        mg::qt::ConsentRequest first = request("opus");
        first.textVersion = ws::kFirstConsentTextVersion;
        CHECK(window.grantFor(first) == mg::qt::ConsentScope::Persistent);
        CHECK(window.grantFor(request("opus")) == mg::qt::ConsentScope::None);
        ws::ConsentStoreFile beside(own / ws::kConsentStoreFileName);
        auto pg = beside.providerGrants().value();
        CHECK(pg.size() == 1 && pg[0].source == "imported" && pg[0].actor == "studio");
        QSettings s(QString::fromStdWString(ini.wstring()), QSettings::IniFormat);
        CHECK(s.contains(legacyKey));
        window.revoke(request("opus"));
        QSettings s2(QString::fromStdWString(ini.wstring()), QSettings::IniFormat);
        CHECK(!s2.contains(legacyKey));
    }
    {
        // Put the legacy key back (an older build): the marker keeps the revoked grant revoked.
        QSettings s(QString::fromStdWString(ini.wstring()), QSettings::IniFormat);
        s.setValue(legacyKey, legacyValue);
        s.sync();
    }
    mg::qt::ConsentStore again(QString::fromStdWString(ini.wstring()));
    CHECK(again.grantFor(request("opus")) == mg::qt::ConsentScope::None);
    {
        // MG-4365 FR-007: the same key first read in a folder where everything was taken back is older than that: it stays withdrawn.
        const fs::path late = d / "window.ini";
        {
            QSettings s(QString::fromStdWString(late.wstring()), QSettings::IniFormat);
            s.setValue(legacyKey, legacyValue);
            s.sync();
        }
        mg::qt::ConsentStore window(QString::fromStdWString(late.wstring()));
        mg::qt::ConsentRequest first = request("opus");
        first.textVersion = ws::kFirstConsentTextVersion;
        CHECK(window.grantFor(first) == mg::qt::ConsentScope::None);
        CHECK(ws::ConsentStoreFile(d / ws::kConsentStoreFileName).load().value().imports.size() == 2);  // it was read here, and only then refused
        CHECK(ws::ConsentStoreFile(d / ws::kConsentStoreFileName).providerGrants().value().empty());
        window.grant(first, mg::qt::ConsentScope::Persistent);  // a new yes counts
        CHECK(window.grantFor(first) == mg::qt::ConsentScope::Persistent);
    }
    std::printf("r6_consent_single_store: OK migrate\n");
    return 0;
}

// ---------------- narrow ----------------
int modeNarrow(const fs::path& fx, const fs::path& scratch) {
    const fs::path d = freshDir(scratch, "narrow");
    setEnv(ws::kConsentStoreEnv, mg::pathToUtf8(d / "consent-store.json"));
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);
    const std::string mock = "mock:" + (fx / "ok.mock.json").generic_string();
    CHECK(runStudio({"studio", "consent", "record", "--project", "A", "--scope", "mock", "--i-agree"}, host).code == 0);
    // Song B: another project.
    auto b = runStudio({"studio", "provider", "send", "--project", "B", "--prompt", "hello", "--provider", mock}, host);
    CHECK_MSG(b.code == 8 && b.errCode() == "studio.consent.required", describe(b));
    // Song C carries A's project id (a pinned run minting it again) but no anchor: still no consent.
    {
        auto a = songOf(projects, "A");
        ws::ConsentStoreFile store(ws::resolveConsentStorePath());
        auto snap = store.load().value();
        CHECK(snap.grants.size() == 1 && snap.grants[0].project == a.info().id.str());
        // Plant a grant for project C's id with a foreign anchor: C has no anchor, so it is not C's grant.
        CHECK(runStudio({"studio", "consent", "show", "--project", "C"}, host).code == 0);
        auto c = songOf(projects, "C");
        CHECK(store.update([&](ws::ConsentSnapshot& s) {
                       ws::ConsentGrant g = snap.grants[0];
                       g.project = c.info().id.str();
                       s.grants.push_back(g);
                       return mg::okStatus();
                   }).ok());
    }
    auto c = runStudio({"studio", "provider", "send", "--project", "C", "--prompt", "hello", "--provider", mock}, host);
    CHECK_MSG(c.code == 8 && c.errCode() == "studio.consent.required", describe(c));
    // A grant for model M does not cover M2.
    const fs::path ini = d / "window.ini";
    mg::qt::ConsentStore window(QString::fromStdWString(ini.wstring()));
    window.grant(request("opus"), mg::qt::ConsentScope::Persistent);
    CHECK(window.grantFor(request("opus")) == mg::qt::ConsentScope::Persistent);
    CHECK(window.grantFor(request("opus-2")) == mg::qt::ConsentScope::None);
    std::printf("r6_consent_single_store: OK narrow\n");
    return 0;
}

// MG-4218 (lead rulings 2026-12-22), through the test hook for the file identity:
//   a song folder whose database file cannot be identified: consent show and a send are refused with
//   studio.consent.place, nothing sent, and consent record records nothing;
//   a file system with no creation time: consent show flags "file unknown" and nothing is refused;
//   the rule: an old consent without a place may cover only the scopes that send nothing (mock, replay).
int modePlace(const fs::path& fx, const fs::path& scratch) {
    const fs::path d = freshDir(scratch, "place");
    setEnv(ws::kConsentStoreEnv, mg::pathToUtf8(d / "consent-store.json"));
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);
    const std::string mock = "mock:" + (fx / "ok.mock.json").generic_string();
    const fs::path song = d / "Song";
    fs::create_directories(song);
    writeFile(song / ws::kSongDatabaseFileName, "x");  // the in-memory host serves the song; the place reads this file
    const std::string dir = mg::pathToUtf8(song);
    CHECK(runStudio({"studio", "consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}, host).code == 0);
    // A send also needs a budget session (studio budget set); it is not what this mode checks.
    CHECK(runStudio({"studio", "budget", "set", "--project", dir, "--session", "studio", "--max-requests", "100"}, host).code == 0);
    auto ok = runStudio({"studio", "provider", "send", "--project", dir, "--prompt", "hello", "--provider", mock}, host);
    CHECK_MSG(ok.code == 0, describe(ok));
    CHECK(!ok.result().isNull() && runStudio({"studio", "consent", "show", "--project", dir}, host).result()["place_file"].isNull());

    // Short names: a song folder spelled C:/Users/RUNNER~1/... (a person with a long user name gets such paths from the temp
    // folder) is the same place as the folder in full, not a moved song that needs consent again.
    {
        const fs::path longSong = fs::weakly_canonical(d) / "Song with a long folder name";
        fs::create_directories(longSong);
        writeFile(longSong / ws::kSongDatabaseFileName, "x");
        if (const auto shortForm = mgtest::shortFormOf(longSong)) {
            const auto full = ws::songPlaceOf(mg::pathToUtf8(longSong)), brief = ws::songPlaceOf(mg::pathToUtf8(*shortForm));
            CHECK(full.ok() && brief.ok() && full.value().known() && full.value().pathKey == brief.value().pathKey &&
                  full.value().fileKey == brief.value().fileKey);
            std::printf("place: a short-name spelling of the song folder is the same place\n");
        } else {
            std::printf("place: no short names on this disk, the short-name spelling is not checked\n");
        }
    }

    // The file cannot be identified.
    ws::setSongFileIdentityForTest([](const fs::path&, bool*) { return std::optional<std::string>{}; });
    auto show = runStudio({"studio", "consent", "show", "--project", dir}, host);
    CHECK_MSG(show.code != 0 && show.errCode() == "studio.consent.place", describe(show));
    auto send = runStudio({"studio", "provider", "send", "--project", dir, "--prompt", "hello", "--provider", mock}, host);
    CHECK_MSG(send.code != 0 && send.errCode() == "studio.consent.place" && send.out.find("\"reply\"") == std::string::npos, describe(send));
    const std::string before = readFile(d / "consent-store.json");
    auto rec = runStudio({"studio", "consent", "record", "--project", dir, "--scope", "replay", "--i-agree"}, host);
    CHECK_MSG(rec.code != 0 && rec.errCode() == "studio.consent.place" && readFile(d / "consent-store.json") == before, describe(rec));
    std::printf("place: an unidentified database file refuses show, send and record (studio.consent.place)\n");

    // No creation time: matched on the folder and file number, flagged, nothing refused.
    ws::setSongFileIdentityForTest([](const fs::path&, bool* complete) {
        if (complete) *complete = false;
        return std::optional<std::string>("1:2");
    });
    const std::string other = mg::pathToUtf8(d / "Other");
    fs::create_directories(d / "Other");
    writeFile(d / "Other" / ws::kSongDatabaseFileName, "x");
    CHECK(runStudio({"studio", "consent", "record", "--project", other, "--scope", "mock", "--i-agree"}, host).code == 0);
    CHECK(runStudio({"studio", "budget", "set", "--project", other, "--session", "studio", "--max-requests", "100"}, host).code == 0);
    auto flagged = runStudio({"studio", "consent", "show", "--project", other}, host);
    CHECK_MSG(flagged.code == 0 && flagged.result()["place_file"].asString() == "unknown" && recorded(flagged, "mock"), describe(flagged));
    auto sent = runStudio({"studio", "provider", "send", "--project", other, "--prompt", "hello", "--provider", mock}, host);
    CHECK_MSG(sent.code == 0, describe(sent));
    ws::setSongFileIdentityForTest(nullptr);
    std::printf("place: no creation time is flagged file unknown and not refused\n");

    // The file system fails while the database file is looked up (reader round 3): that is an unreadable place, never
    // "a song held in memory", which would match the consent of any copy. Two forms: no type at all, and a type that the
    // file system would not tell. A file that is not there stays a song without a place.
    for (const auto type : {fs::file_type::none, fs::file_type::unknown}) {
        ws::setSongFileStatusForTest([type](const fs::path&, std::error_code& ec) {
            ec = type == fs::file_type::none ? std::make_error_code(std::errc::io_error) : std::error_code();
            return fs::file_status(type);
        });
        const auto place = ws::songPlaceOf(dir);
        CHECK(!place.ok() && place.error().code == "ws.consent.place");
        auto blindShow = runStudio({"studio", "consent", "show", "--project", dir}, host);
        CHECK_MSG(blindShow.code != 0 && blindShow.errCode() == "studio.consent.place", describe(blindShow));
        auto blindSend = runStudio({"studio", "provider", "send", "--project", dir, "--prompt", "hello", "--provider", mock}, host);
        CHECK_MSG(blindSend.code != 0 && blindSend.errCode() == "studio.consent.place" && blindSend.out.find("\"reply\"") == std::string::npos,
                  describe(blindSend));
        const std::string held = readFile(d / "consent-store.json");
        auto blindRecord = runStudio({"studio", "consent", "record", "--project", dir, "--scope", "replay", "--i-agree"}, host);
        CHECK_MSG(blindRecord.code != 0 && blindRecord.errCode() == "studio.consent.place" && readFile(d / "consent-store.json") == held,
                  describe(blindRecord));
    }
    ws::setSongFileStatusForTest([](const fs::path&, std::error_code& ec) {
        ec = std::make_error_code(std::errc::no_such_file_or_directory);  // some libraries set the code for a missing file too
        return fs::file_status(fs::file_type::not_found);
    });
    const auto missing = ws::songPlaceOf(dir);
    CHECK(missing.ok() && !missing.value().known());
    ws::setSongFileStatusForTest(nullptr);
    const auto back = ws::songPlaceOf(dir);
    CHECK(back.ok() && back.value().known());
    std::printf("place: a file system error is an unreadable place (studio.consent.place), a missing file is not\n");

    // The rule for old consents.
    CHECK(ws::oldSongConsentMayCover("mock") && ws::oldSongConsentMayCover("replay"));
    for (const char* real : {"claude", "local", "cloud", "remote", "api", ""}) CHECK(!ws::oldSongConsentMayCover(real));
    std::printf("r6_consent_single_store: OK place\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_consent_single_store, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const bool studioWait = argc == 6 && std::string(argv[5]) == "studio-wait";
    if (argc != 4 && !((argc == 5 || studioWait) && (mode == "many" || mode == "shared"))) {
        std::fprintf(stderr, "usage: r6_consent_single_store store|concurrent|path|cross|migrate|narrow|place|all <fixtures> <scratch>\n"
                             "       r6_consent_single_store many <fixtures> <scratch> [rounds [studio-wait]]\n");
        return 2;
    }
    QCoreApplication app(argc, argv);
    if (mode == "shared") return modeShared(mg::pathFromUtf8(argv[2]), mg::pathFromUtf8(argv[3]), argc >= 5 ? std::atoi(argv[4]) : kPrograms,
                                             studioWait ? ws::ConsentStoreOptions{} : ws::ConsentStoreOptions{std::chrono::milliseconds(20000)});
    const fs::path fx = mg::pathFromUtf8(argv[2]);
    const fs::path scratch = mg::pathFromUtf8(argv[3]);
    std::error_code ec;
    fs::create_directories(scratch, ec);
    if (mode == "many") {
        const int rounds = argc >= 5 ? std::atoi(argv[4]) : 2;
        return rounds < 1 ? 2 : modeMany(scratch, rounds, studioWait);
    }
    using Fn = int (*)(const fs::path&, const fs::path&);
    const std::vector<std::pair<std::string, Fn>> modes = {{"store", modeStore},     {"concurrent", modeConcurrent}, {"path", modePath},
                                                           {"cross", modeCross},     {"migrate", modeMigrate},       {"narrow", modeNarrow},
                                                           {"place", modePlace}};
    int rc = 0;
    bool found = false;
    for (const auto& [name, fn] : modes)
        if (mode == "all" || mode == name) {
            found = true;
            if (fn(fx, scratch) != 0) rc = 1;
        }
    if (!found) return 2;
    if (rc == 0 && mode == "all") std::printf("r6_consent_single_store: OK all\n");
    return rc;
}
