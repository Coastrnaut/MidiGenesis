// MG-1379 backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal: `midigenesis_ws studio song create` (in process through
// mg::wscli::run) with mock scripts only. A consent or budget refusal of the song flow's launch names its reason in a form a
// program can read: the refused prerequisite carries `reason_code` equal to the envelope's error.code, the error result's
// fallback block carries the same code beside its prose reason, ok and not_checked items carry none, and the prose stays
// the MG-2870 text, except the brief item of a launch refused before a draft exists (nothing was saved). The same codes come with and without --dry-run; nothing is sent, reserved or stored. A planted error
// result whose refused item has prose only is rejected by the same check.
// Usage: studio_song_reason_code <repo root> <work dir>. Prints "studio_song_reason_code: OK".
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using mg::Json;
using namespace mg::ws;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

constexpr const char* kSeed = "20261203";
fs::path g_root, g_work;

struct Out {
    int code = -1;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
};

Out ws(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    auto j = Json::parse(o.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string describe(const Out& r) { return "exit " + std::to_string(r.code) + " " + r.errCode() + " " + r.env["error"]["message"].asString(); }

std::string song(const std::string& nn) { return (g_root / "tests/fixtures/r6/main/songs" / ("main-" + nn + ".mgl")).string(); }
std::string brief(const std::string& nn) { return (g_root / "tests/cli/studio/song/briefs" / ("main-" + nn + ".json")).string(); }

bool makeProject(const std::string& dir, const std::string& nn) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto opened = openWorkspaceDirectory(dir, "studio_song_reason_code");
    if (!opened.ok() || opened->readOnly) return false;
    auto read = readLegacy(song(nn), *legacyFormatForPath(song(nn)), 1);
    if (!read.ok()) return false;
    auto svc = WorkspaceService::create(*opened->store, "song cli");
    if (!svc.ok()) return false;
    return importLegacy(svc.value(), read.value(), std::nullopt, Actor::user()).ok();
}

std::string project(const std::string& name) {
    const std::string dir = (g_work / name).string();
    EXPECT(makeProject(dir, "01"), "project " + name);
    return dir;
}

bool hasSongBranch(const std::string& dir) {
    auto r = ws({"branch", "list", "--project", dir});
    for (const auto& b : r.result()["branches"].asArray())
        if (b["name"].asString().rfind("song-", 0) == 0) return true;
    return false;
}

int g_minute = 0;
std::string nextClock() {
    char buf[32];
    std::snprintf(buf, sizeof buf, "2026-12-05T%02d:%02d:00Z", (g_minute / 60) % 24, g_minute % 60);
    ++g_minute;
    return buf;
}

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return p.string();
}

std::string mockScript() {
    Json reply = Json::object();
    reply["text"] = "{\"mgl\":\"MGL 1\\n\"}";
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = Json::array();
    authored["replies"].push(reply);
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = "reason";
    d["replies"] = authored;
    return writeFile("reason.mock.json", d.dump());
}

Out create(const std::string& dir, bool dryRun) {
    std::vector<std::string> a = {"song", "create", "--brief", brief("01"), "--until", "plan", "--seed", kSeed, "--clock", nextClock(),
                                  "--project", dir, "--provider", "mock:" + mockScript()};
    if (dryRun) a.push_back("--dry-run");
    return ws(a);
}

bool dottedCode(const std::string& s) {
    if (s.empty() || s.find('.') == std::string::npos) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.')) return false;
    return true;
}

// The check of the acceptance: every refused item names the envelope's code; ok and not_checked items carry none; the
// fallback block carries the same code. Returns "" when the result passes, else why not.
std::string reasonDefect(const Json& result, const std::string& errorCode) {
    if (!dottedCode(errorCode)) return "the error code '" + errorCode + "' is not a dotted code";
    int refused = 0;
    for (const auto& p : result["prerequisites"].asArray()) {
        const std::string status = p["status"].asString();
        if (status == "refused") {
            ++refused;
            if (!p["reason_code"].isString()) return p["name"].asString() + " is refused with prose only";
            if (p["reason_code"].asString() != errorCode) return p["name"].asString() + " names " + p["reason_code"].asString() + ", not " + errorCode;
        } else if (p.contains("reason_code")) {
            return p["name"].asString() + " (" + status + ") carries a reason code";
        }
    }
    if (refused != 1) return std::to_string(refused) + " refused items";
    if (!result["fallback"]["reason_code"].isString() || result["fallback"]["reason_code"].asString() != errorCode) return "the fallback block does not carry the code";
    if (!result["fallback"]["reason"].isString() || result["fallback"]["reason"].asString().empty()) return "the prose fallback reason is gone";
    return "";
}

// The prose of each item (FR-004).
std::string details(const Json& list) {
    std::string s;
    for (const auto& p : list.asArray())
        if (p["name"].asString() != "provider") s += p["name"].asString() + ":" + p["detail"].asString() + ";";
    return s;
}

std::string requestsOf(const std::string& dir) {
    auto b = ws({"budget", "show", "--project", dir});
    return b.result().dump();
}

struct Case {
    std::string name;
    bool consent;
    std::vector<std::string> budget;  // studio budget set arguments; empty = no session
    int exit;
    std::string code;
    std::string detailText;
};

std::string runCase(const Case& c, bool dryRun) {
    const std::string dir = project(c.name + (dryRun ? "-dry" : "-real"));
    if (c.consent) EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent " + c.name);
    if (!c.budget.empty()) {
        std::vector<std::string> a = {"budget", "set", "--project", dir, "--session", "studio"};
        a.insert(a.end(), c.budget.begin(), c.budget.end());
        EXPECT(ws(a).code == 0, "budget " + c.name);
    }
    const std::string before = requestsOf(dir);
    auto r = create(dir, dryRun);
    const std::string tag = c.name + (dryRun ? " (dry run)" : " (no dry run)");
    EXPECT(r.code == c.exit, tag + " exits " + std::to_string(c.exit) + ": " + describe(r));
    EXPECT(r.errCode() == c.code, tag + " error code " + c.code + ": " + describe(r));
    const std::string defect = reasonDefect(r.result(), r.errCode());
    EXPECT(defect.empty(), tag + ": " + defect);
    EXPECT(details(r.result()["prerequisites"]) == c.detailText, tag + " prose kept: " + details(r.result()["prerequisites"]));
    EXPECT(r.result()["calls"].asInt() == 0, tag + ": 0 calls");
    // Acceptance 7: no song branch, with and without --dry-run (MG-1379: the launch is checked before the draft is made).
    EXPECT(!hasSongBranch(dir), tag + ": no song branch");
    EXPECT(requestsOf(dir) == before, tag + ": no reservation or request was booked");
    std::printf("%s: %s %s\n", tag.c_str(), r.errCode().c_str(), r.result()["prerequisites"].dump().c_str());
    return r.result().dump();
}

void run() {
    const std::string head = "brief:the brief was read; nothing was saved;";
    const std::string consentRefused = head + "consent:no consent is recorded for this provider class;budget:checked only after consent;";
    const std::string budgetRefused = head + "consent:consent is recorded for this provider class;budget:the budget session does not admit the request;";
    const std::vector<Case> cases = {
        {"noconsent", false, {}, 8, "studio.consent.required", consentRefused},
        {"nosession", true, {}, 9, "studio.budget.no_session", budgetRefused},
        {"exhausted", true, {"--max-output-tokens", "1"}, 9, "studio.budget.exhausted", budgetRefused},
    };
    std::string plantedSource;
    for (const auto& c : cases) {
        const std::string dry = runCase(c, true);
        runCase(c, false);
        if (c.name == "nosession") plantedSource = dry;
    }
    // MG-1379: after a refused launch the person records consent and a budget, and the same command starts the flow; a
    // draft left by the refusal would stop it with studio.song.exists.
    {
        const std::string dir = (g_work / "noconsent-real").string();
        EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent after the refusal");
        EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget after the refusal");
        auto again = create(dir, true);
        EXPECT(again.code == 0 && again.result()["outcome"].asString() == "would_send", "the flow starts after the refusal: " + describe(again));
    }
    // Edge case: a consent record that can't be read. The refused item has the store's own code and doesn't say that no consent
    // is recorded. The store of the test run is planted, never the person's.
    EXPECT(consentPlaceIsGiven(), "the test run has its own consent store");
    if (consentPlaceIsGiven()) {
        const fs::path store = resolveConsentStorePath();
        std::string kept;
        {
            std::ifstream in(store, std::ios::binary);
            kept.assign(std::istreambuf_iterator<char>(in), {});
        }
        const auto put = [&store](const std::string& text) { std::ofstream(store, std::ios::binary) << text; };
        EXPECT(!kept.empty(), "the consent store has the answers of the cases above");
        const std::string dir = project("unreadable");
        for (const bool dryRun : {true, false}) {
            put("{not json");
            auto r = create(dir, dryRun);
            put(kept);
            const std::string tag = std::string("unreadable") + (dryRun ? " (dry run)" : " (no dry run)");
            EXPECT(r.code != 0 && r.errCode() == "studio.consent.store_damaged", tag + ": " + describe(r));
            const std::string defect = reasonDefect(r.result(), r.errCode());
            EXPECT(defect.empty(), tag + ": " + defect);
            EXPECT(details(r.result()["prerequisites"]) == head + "consent:the consent record cannot be read;budget:checked only after consent;",
                   tag + ": " + details(r.result()["prerequisites"]));
            EXPECT(!hasSongBranch(dir), tag + ": no song branch");
        }
    }
    // The admitting case: would_send, every item ok, no item carries a code.
    const std::string dir = project("admits");
    EXPECT(ws({"consent", "record", "--project", dir, "--scope", "mock", "--i-agree"}).code == 0, "consent admits");
    EXPECT(ws({"budget", "set", "--project", dir, "--session", "studio", "--max-requests", "5"}).code == 0, "budget admits");
    auto ok = create(dir, true);
    EXPECT(ok.code == 0 && ok.result()["outcome"].asString() == "would_send", "admitting dry run would send: " + describe(ok));
    for (const auto& p : ok.result()["prerequisites"].asArray())
        EXPECT(p["status"].asString() == "ok" && !p.contains("reason_code"), "admitting: " + p.dump());
    EXPECT(!ok.result()["fallback"].contains("reason_code"), "admitting: no fallback code");
    // Planted: the refused item with prose only (and the fallback without its code) is rejected by the same check.
    auto parsed = Json::parse(plantedSource);
    EXPECT(parsed.ok(), "planted source parses");
    if (parsed.ok()) {
        Json planted = parsed.value();
        Json list = Json::array();
        for (const auto& p : planted["prerequisites"].asArray()) {
            Json q = Json::object();
            for (const auto& [k, v] : p.asObject())
                if (k != "reason_code") q[k] = v;
            list.push(q);
        }
        planted["prerequisites"] = list;
        EXPECT(!reasonDefect(planted, "studio.budget.no_session").empty(), "planted: a refused item with prose only is rejected");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_reason_code, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 3) {
        std::printf("usage: studio_song_reason_code <repo root> <work dir>\n");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    g_root = fs::path(argv[1]);
    g_work = fs::path(argv[2]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    run();
    if (g_failures) {
        std::printf("studio_song_reason_code: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_song_reason_code: OK\n");
    return 0;
}
