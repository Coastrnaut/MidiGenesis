// MG-4218 (cli.consent_place): a copied, restored or archived song carries no provider consent, on the released
// midigenesis_ws host over real song folders and a scratch consent store (MIDIGENESIS_CONSENT_STORE, never the
// person's). Only the mock scope with a fixture file is used: nothing leaves the machine, 0 USD.
//   consent_place_check <midigenesis_ws> <provider fixtures dir> <scratch dir> [<midigenesis_ws_mcp>]
// Ways: C1 folder copy, C2 backup and restore, C4 archive export and restore, C5 a backup restored into the original
// folder after it was removed, C6 a renamed folder (note moved). Each time the original keeps its consent and a provider
// call from the copy is refused with nothing sent. Consenting again in a copy leaves the original's consent. Ordinary
// work (a write through the store, a reopen) keeps the consent. A consent written as an older build wrote it (no place)
// covers the original, is tied to it by the first writing command (not by a dry run) and then not by a copy. The store
// never holds a folder path. Planted: the check without the place (today's rule) lets the C1 copy through.
// AC-4 autosave (Lead 2026-12-23): an edit stored by the studio's autosave (not an explicit save), the song closed and
// reopened, keeps the consent, and a copy of that folder asks again. Planted (patch outside src, MidiGenesis-tmp/
// spec-handover/planted-4218-autosave-anchor.patch): an autosave store that rewrites the song's consent anchor.
// Lead rulings 2026-12-22: consenting again in a copy of a song with an old consent leaves that old consent (planted:
// the erase of the first build takes it away); a copy used before the original carries the old consent and the original
// then asks again (the documented limit). SC-003: with midigenesis_ws_mcp given, the song's writer is ended during a
// write (only the process this test started) and the reopened song keeps its consent.
// Prints "consent_place_check: OK" on success.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QProcess>
#include <QProcessEnvironment>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace fs = std::filesystem;
using mg::Json;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                   \
    do {                                                                     \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            std::fprintf(stderr, "FAIL: %s\n", std::string(what).c_str()); \
        }                                                                    \
    } while (0)

QString g_exe;
fs::path g_store;
std::string g_mock;

struct Run {
    int code = -1;
    std::string out;
    Json env;
};

Run runWs(const QStringList& args) {
    QProcess p;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromUtf8(ws::kConsentStoreEnv), QString::fromStdString(mg::pathToUtf8(g_store)));
    p.setProcessEnvironment(env);
    p.start(g_exe, args);
    Run r;
    if (!p.waitForFinished(120000)) {
        p.kill();
        p.waitForFinished(5000);
        return r;
    }
    r.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    r.out = p.readAllStandardOutput().toStdString();
    if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
    return r;
}
QString q(const fs::path& p) { return QString::fromStdString(mg::pathToUtf8(p)); }
std::string describe(const Run& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 400); }
std::string errCode(const Run& r) { return r.env["error"]["code"].isString() ? r.env["error"]["code"].asString() : std::string(); }

bool makeSong(const fs::path& dir, const std::string& title) {
    const Run r = runWs({"create", q(dir), "--title", QString::fromStdString(title), "--json"});
    EXPECT(r.code == 0, "create " + title + ": " + describe(r));
    return r.code == 0;
}
bool consent(const fs::path& dir) {
    const Run r = runWs({"studio", "consent", "record", "--project", q(dir), "--scope", "mock", "--i-agree", "--json"});
    EXPECT(r.code == 0, "consent record in " + dir.filename().string() + ": " + describe(r));
    return r.code == 0;
}
// The mock entry of `studio consent show`: {recorded, note}.
std::pair<bool, std::string> shown(const fs::path& dir, bool dryRun = false) {
    QStringList args = {"studio", "consent", "show", "--project", q(dir), "--json"};
    if (dryRun) args << "--dry-run";
    const Run r = runWs(args);
    EXPECT(r.code == 0, "consent show in " + dir.filename().string() + ": " + describe(r));
    for (const auto& e : r.env["result"]["consents"].asArray())
        if (e["scope"].asString() == "mock") return {e["recorded"].asBool(), e["note"].isString() ? e["note"].asString() : std::string()};
    return {false, "missing"};
}
// A send that is meant to go through also needs a budget session; one is opened first (exit 7 when the song,
// copied with its folder, already has one). A refused send is refused at the consent step, before the budget.
Run sendOk(const fs::path& dir) {
    const Run b = runWs({"studio", "budget", "set", "--project", q(dir), "--session", "studio", "--max-requests", "100", "--json"});
    EXPECT(b.code == 0 || (b.code == 7 && errCode(b) == "ws.service.exists"), "budget set in " + dir.filename().string() + ": " + describe(b));
    return runWs({"studio", "provider", "send", "--project", q(dir), "--prompt", "hello", "--provider", QString::fromStdString(g_mock), "--json"});
}
Run send(const fs::path& dir) {
    return runWs({"studio", "provider", "send", "--project", q(dir), "--prompt", "hello", "--provider", QString::fromStdString(g_mock), "--json"});
}
// The person's "Open to AI" on a restored copy that is closed to AI (MG-4303).
bool openToAi(const fs::path& dir) {
    auto s = ws::SqliteWorkspaceStore::open(mg::pathToUtf8(dir / ws::kDatabaseFileName));
    if (!s.ok()) return false;
    auto svc = ws::WorkspaceService::open(*s.value());
    if (!svc.ok()) return false;
    ws::PrivateMarksChange step;
    step.openCopy = true;
    return svc->changePrivateMarks(step, ws::Actor::user()).ok();
}
// A copy: no consent, the note, a refused send that names the reason; and the original still has its consent.
void expectNoConsent(const std::string& way, const fs::path& copy, const std::string& note, const fs::path& original) {
    const auto s = shown(copy);
    EXPECT(!s.first && s.second == note, way + ": the copy shows no consent with note '" + note + "' (got " + (s.first ? "recorded" : "none") +
                                             ", note '" + s.second + "')");
    Run r = send(copy);
    // Ruling 609 (owner decision 499): a restored copy whose original isn't found stays closed to AI until the person opens it; the
    // refusal names that first. The person's one step opens it, and then the consent rule of this test holds.
    if (r.code == 7 && errCode(r) == "private.unreadable") {
        EXPECT(openToAi(copy), way + ": the person opens the restored copy to AI");
        r = send(copy);
    }
    EXPECT(r.code == 8 && errCode(r) == "studio.consent.required" && r.out.find(ws::consentNoteSentence(note)) != std::string::npos,
           way + ": a send from the copy is refused with the reason: " + describe(r));
    if (!original.empty()) EXPECT(shown(original).first, way + ": the original keeps its consent");
    std::printf("%s: no consent, note %s, send refused%s\n", way.c_str(), note.c_str(), original.empty() ? "" : ", original kept");
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// The grant as the check before MG-4218 read it: project id, anchor and scope only (no place).
bool coveredWithoutPlace(const fs::path& dir) {
    ws::SqliteOptions ro;
    ro.readOnly = true;
    auto s = ws::SqliteWorkspaceStore::open(mg::pathToUtf8(dir / ws::kDatabaseFileName), ro);
    if (!s.ok()) return false;
    auto svc = ws::WorkspaceService::open(*s.value());
    if (!svc.ok()) return false;
    ws::ConsentStoreFile store(g_store);
    auto g = ws::findSongConsent(store, svc.value(), "mock", false, ws::utcNow());
    return g.ok() && g.value().has_value();
}

// Does the stored head of the song (read only) hold a track of this name?
bool headHasTrack(const fs::path& dir, const std::string& name) {
    ws::SqliteOptions ro;
    ro.readOnly = true;
    auto s = ws::SqliteWorkspaceStore::open(mg::pathToUtf8(dir / ws::kDatabaseFileName), ro);
    if (!s.ok()) return false;
    auto svc = ws::WorkspaceService::open(*s.value());
    if (!svc.ok()) return false;
    auto snap = svc.value().snapshot("main");
    if (!snap.ok()) return false;
    for (const auto& t : snap.value().envelope.score.tracks)
        if (t.name == name) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(consent_place_check, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: consent_place_check <midigenesis_ws> <provider fixtures dir> <scratch dir> [<midigenesis_ws_mcp>]\n");
        return 2;
    }
    int qargc = 1;
    char qname[] = "consent_place_check";
    char* qargv[] = {qname, nullptr};
    QCoreApplication app(qargc, qargv);  // the storage driver is a Qt plugin
    g_exe = QString::fromLocal8Bit(argv[1]);
    g_mock = "mock:" + (mg::pathFromUtf8(argv[2]) / "ok.mock.json").generic_string();
    const fs::path root = mg::pathFromUtf8(argv[3]);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    g_store = root / "consent-store.json";

    // The original: consent recorded, shown and used.
    const fs::path a = root / "SongA";
    if (!makeSong(a, "Song A") || !consent(a)) return 1;
    EXPECT(shown(a).first, "the original shows its consent");
    EXPECT(sendOk(a).code == 0, "a send from the original works");

    // C1: a plain folder copy.
    const fs::path c1 = root / "SongA-copy";
    fs::copy(a, c1, fs::copy_options::recursive, ec);
    EXPECT(!ec, "copy the folder");
    fs::remove(c1 / ws::kLockFileName, ec);
    expectNoConsent("C1 folder copy", c1, ws::kConsentNoteCopy, a);
    // Planted: the check without the place (today's rule) lets the copy through.
    const bool caught = coveredWithoutPlace(c1);
    EXPECT(caught, "the planted check without the place covers the copy");
    std::printf("planted fault (a check that ignores the place lets the copy through): %s\n", caught ? "caught" : "MISSED");
    // Consenting again in the copy leaves the original's consent.
    if (consent(c1)) {
        EXPECT(shown(c1).first && shown(a).first, "after consenting in the copy both songs show consent");
        std::printf("consent again in the copy: copy and original both consented\n");
    }

    // C2: backup and restore into a new folder.
    const Run bk = runWs({"backup", q(a), "--into", q(root / "backups"), "--json"});
    EXPECT(bk.code == 0 && bk.env["backup"].isString(), "backup: " + describe(bk));
    const fs::path backupDir = mg::pathFromUtf8(bk.env["backup"].asString());
    const fs::path c2 = root / "SongA-restored";
    const Run rs = runWs({"restore", q(backupDir), "--into", q(c2), "--json"});
    EXPECT(rs.code == 0, "restore: " + describe(rs));
    expectNoConsent("C2 backup restored", c2, ws::kConsentNoteCopy, a);

    // C4: an archive, unpacked into a new folder.
    const fs::path archive = root / "SongA.mgarchive";
    const Run ex = runWs({"export", q(a), "--out", q(archive), "--format", "archive", "--json"});
    EXPECT(ex.code == 0, "export the archive: " + describe(ex));
    const fs::path c4 = root / "SongA-unpacked";
    const Run im = runWs({"restore", q(archive), "--into", q(c4), "--json"});
    EXPECT(im.code == 0, "unpack the archive: " + describe(im));
    expectNoConsent("C4 archive unpacked", c4, ws::kConsentNoteCopy, a);

    // C5: a backup restored into the original's own folder after it was removed.
    const fs::path s = root / "SongS";
    if (makeSong(s, "Song S") && consent(s)) {
        const Run b5 = runWs({"backup", q(s), "--into", q(root / "backups-s"), "--json"});
        EXPECT(b5.code == 0, "backup S: " + describe(b5));
        fs::remove_all(s, ec);
        const Run r5 = runWs({"restore", q(mg::pathFromUtf8(b5.env["backup"].asString())), "--into", q(s), "--json"});
        EXPECT(r5.code == 0, "restore S into its own folder: " + describe(r5));
        expectNoConsent("C5 restored into the original folder", s, ws::kConsentNoteCopy, {});
    }

    // C6: a moved (renamed) song asks again and says it was moved.
    const fs::path m0 = root / "SongM", m1 = root / "SongM-moved";
    if (makeSong(m0, "Song M") && consent(m0)) {
        fs::rename(m0, m1, ec);
        EXPECT(!ec, "rename the folder");
        expectNoConsent("C6 moved", m1, ws::kConsentNoteMoved, {});
    }

    // AC-4: a write into the song through its store and a reopen keep the consent.
    {
        auto opened = ws::openWorkspaceDirectory(mg::pathToUtf8(a), "consent_place_check");
        EXPECT(opened.ok() && !opened->readOnly, "open the original for writing");
        if (opened.ok()) {
            auto svc = ws::WorkspaceService::open(*opened->store);
            EXPECT(svc.ok() && svc.value().setViewPreference("test.mg4218", "saved", "yes").ok(), "write into the original");
        }
    }
    EXPECT(shown(a).first, "AC-4: after a write and a reopen the original keeps its consent");
    std::printf("AC-4 write and reopen: consent kept\n");

    // AC-4 autosave: the edit is stored by the autosave, with the calls the studio window makes (StudioDocument:
    // takeDue when the pause has passed, storeEdit on the writer, finishAsync; src/gui/document.cpp:241-268), without its
    // timer and writer thread. No explicit save is made. Then the song is closed, reopened and copied.
    {
        bool stored = false;
        auto opened = ws::openWorkspaceDirectory(mg::pathToUtf8(a), "consent_place_check");
        EXPECT(opened.ok() && !opened->readOnly, "autosave: open the original for writing");
        if (opened.ok()) {
            auto svc = ws::WorkspaceService::open(*opened->store);
            EXPECT(svc.ok(), "autosave: open the song");
            if (svc.ok()) {
                auto bridge = ws::DocumentBridge::attach(svc.value());
                EXPECT(bridge.ok(), "autosave: attach the editor");
                ws::SaveTracker tracker;
                if (bridge.ok()) {
                    auto autosave = ws::EditAutosave::create(bridge.value(), tracker);  // the studio's default pause
                    EXPECT(autosave.ok(), "autosave: create");
                    if (autosave.ok()) {
                        ws::EditAutosave& as = autosave.value();
                        as.setAsyncStore(true);
                        mg::Composition edited = as.working();
                        mg::Track t;
                        t.id = edited.allocateId();
                        t.name = "Autosaved";
                        mg::Note n;
                        n.id = edited.allocateId();
                        n.start = 0;
                        n.duration = 480;
                        n.pitch = 64;
                        t.notes.push_back(n);
                        edited.tracks.push_back(t);
                        const auto first = as.completed(edited, "add a track", 0);
                        EXPECT(first.outcome == ws::FlushOutcome::Nothing, "autosave: the edit waits for the pause (nothing stored yet)");
                        EXPECT(!as.takeDue(ws::kDefaultAutosaveDebounceMs - 1).has_value(), "autosave: nothing is due inside the pause");
                        auto job = as.takeDue(ws::kDefaultAutosaveDebounceMs + 1);
                        EXPECT(job.has_value(), "autosave: the edit is due after the pause");
                        if (job) {
                            const std::uint64_t ticket = job->ticket;
                            const auto done = as.finishAsync(ticket, ws::storeEdit(svc.value(), *job));
                            stored = done.outcome == ws::FlushOutcome::Committed;
                        }
                    }
                }
            }
        }
        EXPECT(stored, "autosave: the autosave stored the edit");
    }  // the song is closed here (its lock released)
    EXPECT(headHasTrack(a, "Autosaved"), "autosave: the reopened song holds the autosaved edit");
    {
        const auto kept = shown(a);
        EXPECT(kept.first, "AC-4 autosave: after an autosave, a close and a reopen the original keeps its consent (note '" + kept.second + "')");
    }
    EXPECT(sendOk(a).code == 0, "AC-4 autosave: a send from the reopened song works");
    const fs::path ac = root / "SongA-autosaved-copy";
    fs::copy(a, ac, fs::copy_options::recursive, ec);
    EXPECT(!ec, "autosave: copy the folder");
    fs::remove(ac / ws::kLockFileName, ec);
    expectNoConsent("AC-4 autosave copy", ac, ws::kConsentNoteCopy, a);
    std::printf("AC-4 autosave, close and reopen: consent kept; a copy asks again\n");

    // SC-003: the writer ends during a write (killed while composing a draft) and the song is reopened.
    if (argc >= 5) {
        QProcess host;
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert(QString::fromUtf8(ws::kConsentStoreEnv), QString::fromStdString(mg::pathToUtf8(g_store)));
        host.setProcessEnvironment(env);
        host.start(QString::fromLocal8Bit(argv[4]), {"--workspace", q(a), "--grant-propose"});
        EXPECT(host.waitForStarted(30000), "start the song's writer");
        host.write("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{},"
                   "\"clientInfo\":{\"name\":\"t\",\"version\":\"1\"}}}\n");
        std::string seen;
        for (int i = 0; i < 300 && seen.find("protocolVersion") == std::string::npos; ++i) {
            host.waitForReadyRead(100);
            seen += host.readAllStandardOutput().toStdString();
        }
        EXPECT(seen.find("protocolVersion") != std::string::npos, "the writer answers");
        host.write("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n"
                   "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"song.compose_draft\",\"arguments\":{\"critique_rounds\":0}}}\n");
        host.waitForBytesWritten(5000);
        // Wait until the draft has started writing (the database or its journal grows), then end the writer.
        const auto size = [&] {
            std::uintmax_t n = 0;
            for (const char* f : {"workspace.sqlite", "workspace.sqlite-wal"}) {
                std::error_code e;
                const auto s = fs::file_size(a / f, e);
                if (!e) n += s;
            }
            return n;
        };
        const auto start = size();
        for (int i = 0; i < 200 && size() == start; ++i) host.waitForReadyRead(50);
        const bool writing = size() != start;
        host.kill();  // only the process this test started
        host.waitForFinished(30000);
        EXPECT(host.exitStatus() == QProcess::CrashExit || host.exitCode() != 0, "the writer was ended, not closed");
        EXPECT(shown(a).first, "SC-003: after the writer was ended the reopened song keeps its consent");
        EXPECT(sendOk(a).code == 0, "SC-003: a send from the reopened song works");
        std::printf("SC-003 writer ended %s: consent kept after the reopen\n", writing ? "during a write" : "before its write was seen");
    } else {
        std::printf("SC-003 not run: no midigenesis_ws_mcp given\n");
    }

    // AC-5: a consent written as an older build wrote it (no place).
    const fs::path l = root / "SongL";
    if (makeSong(l, "Song L") && consent(l)) {
        ws::ConsentStoreFile store(g_store);
        auto stripped = store.update([&](ws::ConsentSnapshot& snap) {
            for (auto& g : snap.grants)
                if (g.kind == "song") {
                    g.place.clear();
                    g.file.clear();
                }
            return mg::okStatus();
        });
        EXPECT(stripped.ok(), "write the old form of the consents");
        EXPECT(shown(l, true).first, "AC-5: the old consent covers the original in a dry run");
        EXPECT(readFile(g_store).find("\"place\"") == std::string::npos, "AC-5: a dry run ties nothing to a place");
        EXPECT(sendOk(l).code == 0, "AC-5: a send from the original works and ties the old consent to it");
        EXPECT(readFile(g_store).find("\"place\"") != std::string::npos, "AC-5: the old consent now has a place");
        const fs::path lc = root / "SongL-copy";
        fs::copy(l, lc, fs::copy_options::recursive, ec);
        fs::remove(lc / ws::kLockFileName, ec);
        expectNoConsent("AC-5 copy after the old consent was tied", lc, ws::kConsentNoteCopy, l);
    }

    // An old consent and a copy made before it was tied: consenting again in the copy leaves the old consent, which
    // then covers the original (lead ruling: a copy never takes the original's consent away).
    const auto stripPlaces = [&] {
        ws::ConsentStoreFile store(g_store);
        return store
            .update([&](ws::ConsentSnapshot& snap) {
                for (auto& g : snap.grants)
                    if (g.kind == "song") {
                        g.place.clear();
                        g.file.clear();
                    }
                return mg::okStatus();
            })
            .ok();
    };
    const auto oldGrants = [&] {
        std::size_t n = 0;
        ws::ConsentStoreFile store(g_store);
        if (auto s = store.load(); s.ok())
            for (const auto& g : s.value().grants)
                if (g.kind == "song" && g.place.empty()) ++n;
        return n;
    };
    const fs::path h = root / "SongH", hc = root / "SongH-copy";
    if (makeSong(h, "Song H") && consent(h) && stripPlaces()) {
        fs::copy(h, hc, fs::copy_options::recursive, ec);
        fs::remove(hc / ws::kLockFileName, ec);
        const std::size_t oldBefore = oldGrants();
        EXPECT(oldBefore > 0, "the old consents are in the store");
        EXPECT(consent(hc), "consent again in the copy");
        const bool kept = oldGrants() == oldBefore;
        EXPECT(kept, "consenting in the copy leaves the old consent");
        std::printf("planted fault (the first build's erase takes the old consent away): %s\n", kept ? "caught" : "MISSED");
        EXPECT(shown(h).first, "the original is still covered by its old consent");
        EXPECT(shown(hc).first, "the copy is covered by its own consent");
        std::printf("old consent and consent again in a copy: original and copy both consented\n");
    }
    // The documented limit: a copy used first takes the old consent; the original then asks again.
    const fs::path u = root / "SongU", uc = root / "SongU-copy";
    if (makeSong(u, "Song U") && consent(u) && stripPlaces()) {
        fs::copy(u, uc, fs::copy_options::recursive, ec);
        fs::remove(uc / ws::kLockFileName, ec);
        EXPECT(sendOk(uc).code == 0, "limit: the copy used first is covered by the old consent");
        const auto origShown = shown(u);
        EXPECT(!origShown.first, "limit: the original then asks again");
        EXPECT(consent(u) && shown(u).first && shown(uc).first, "limit: consenting again in the original covers it; the copy keeps its tie");
        std::printf("limit: a copy used first carries the old consent; the original asks again\n");
    }

    // SC-005: the store holds no folder path.
    const std::string text = lower(readFile(g_store));
    const std::string rootText = lower(mg::pathToUtf8(root));
    const std::string rootGeneric = lower(root.generic_string());
    EXPECT(!text.empty() && text.find(rootText) == std::string::npos && text.find(rootGeneric) == std::string::npos &&
               text.find("songa") == std::string::npos,
           "the consent store holds no folder path");
    std::printf("store: no folder path\n");

    if (g_failures) {
        std::fprintf(stderr, "consent_place_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("consent_place_check: OK\n");
    return 0;
}
