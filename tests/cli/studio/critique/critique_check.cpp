// MG-731: critique commands. Qt-free checks; the independent critic offline and the in-process mock provider
// only for the role critic (labelled mock, never a real model), 0 outbound connections, 0 USD.
//   r6_studio_critique_check run <scratch dir>                                    core.r6_studio_critique_run
//   r6_studio_critique_check cli <midigenesis_ws|none> <work dir> <transcript>    cli.r6_studio_critique
//   r6_studio_critique_check local <scratch dir>                                  core.studio_critique_local_qwen (MG-1459)
// Mode local drives `critique run --provider local:qwen` through a stand-in for the host's loopback call (no socket; its
// reply is never a model result) with a scratch consent store. MG-4291: the marks on that model's comment.
// Prints "r6_studio_critique_check: OK <mode>" on success; mode cli prints "skip: ..." first when midigenesis_ws is absent.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// Eight bars of melody and bass with a few deliberate outliers, so the critic has something to localize.
mg::Composition seed(int variant = 0) {
    mg::Composition c;
    c.title = "Critique check";
    mg::Track mel;
    mel.id = c.allocateId();
    mel.name = "Melody";
    mel.role = mg::TrackRole::Lead;
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = mg::TrackRole::Bass;
    for (int bar = 0; bar < 8; ++bar) {
        for (int i = 0; i < 4; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = bar * 1920 + i * 480;
            n.duration = 480;
            n.pitch = 64 + ((bar * 3 + i * 2) % 7) + (bar == 5 ? 14 : 0) + variant;
            n.velocity = bar == 6 ? 120 : 80;
            mel.notes.push_back(n);
        }
        mg::Note b;
        b.id = c.allocateId();
        b.start = bar * 1920;
        b.duration = 1920;
        b.pitch = 40 + (bar % 4) * 2;
        bass.notes.push_back(b);
    }
    c.tracks.push_back(mel);
    c.tracks.push_back(bass);
    return c;
}

// An mg.mock_script v1 file with one authored reply (a JSON commentary) and an optional fault on call 1.
fs::path mockScript(const fs::path& file, const std::string& commentary, const std::string& faultOnFirstCall = {}) {
    Json reply = Json::object();
    Json body = Json::object();
    body["commentary"] = commentary;
    reply["text"] = body.dump();
    reply["stop_reason"] = "end_turn";
    Json rs = Json::array();
    rs.push(reply);
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = rs;
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = "critique-check";
    d["replies"] = authored;
    if (!faultOnFirstCall.empty()) {
        Json f = Json::object();
        f["call"] = 1;
        f["fault"] = faultOnFirstCall;
        Json fs_ = Json::array();
        fs_.push(f);
        Json sched = Json::object();
        sched["format"] = "mg.fault_schedule";
        sched["version"] = 1;
        sched["id"] = "critique-check-fault";
        sched["faults"] = fs_;
        d["faults"] = sched;
    }
    writeFile(file, d.dump());
    return file;
}

// ---------------- in-process host ----------------
struct Projects {
    std::map<std::string, std::shared_ptr<ws::MemoryWorkspaceStore>> stores;
};

st::Host testHost(const std::shared_ptr<Projects>& projects) {
    st::Host h;
    h.program = "r6_studio_critique_check";
    h.openProject = [projects](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        auto it = projects->stores.find(dir);
        if (it == projects->stores.end()) return mg::Result<st::ProjectAccess>::fail("ws.cli.not_found", "no such test project");
        st::ProjectAccess a;
        a.store = it->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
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
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 700) + " " + r.err.substr(0, 300); }

struct Song {
    std::shared_ptr<Projects> projects = std::make_shared<Projects>();
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    st::Host host;
    Song() {
        auto svc = ws::WorkspaceService::create(*store, "Critique check").value();
        commit(seed(0), "seed");
        projects->stores["p"] = store;
        host = testHost(projects);
    }
    ws::WorkspaceService service() { return ws::WorkspaceService::open(*store).value(); }
    ws::Snapshot head() { return service().snapshot("main").value(); }
    void commit(const mg::Composition& c, const std::string& why) {
        auto svc = service();
        auto snap = svc.snapshot("main").value();
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, why, "song", {}};
        if (!svc.commit(req, ws::Actor::user()).ok()) std::printf("FAIL commit %s\n", why.c_str());
    }
};

// The studio's critique of a score: the independent critic on the score only, default options.
std::string studioReport(const mg::Composition& score) {
    mg::orch::CriticInput in;
    in.score = score;
    return mg::orch::criticReportToJson(mg::orch::critique(in)).dump();
}

// ---------------- mode run ----------------
int modeRun(const fs::path& dir) {
    Song song;
    const auto first = song.head();
    song.commit(seed(1), "second version");
    const auto second = song.head();

    // US1: the independent critic on the head.
    RunOut a = runStudio({"studio", "critique", "run", "--project", "p", "--seed", "7"}, song.host);
    EXPECT(a.code == 0, "critique run exits 0 " + describe(a));
    const Json& ra = a.result();
    EXPECT(ra["critic"].asString() == "independent" && ra["state"].asString() == "recorded" && ra["recorded"].asBool(), "independent, recorded");
    EXPECT(ra["basis"].asString() == "diagnostic, not quality", "basis");
    EXPECT(ra["revision"].asString() == second.revision.id.str() && ra["content_hash"].asString() == second.revision.envelopeHash, "the head's revision");
    EXPECT(ra["thresholds"]["flag_threshold"].asDouble() == 0.15 && ra["thresholds"]["max_findings"].asInt() == 64 &&
               ra["thresholds"]["metrics"].size() > 0,
           "thresholds reported");
    EXPECT(ra["provenance"]["source"].asString() == "offline" && ra["provenance"]["calls"].asInt() == 0, "offline, no provider call");
    EXPECT(ra["report"].dump() == studioReport(second.envelope.score), "the report equals the studio's critique of the revision");
    EXPECT(ra["findings"].asInt() == static_cast<std::int64_t>(ra["report"]["findings"].size()), "finding count");
    EXPECT(ra["main_unchanged"].asBool() && song.head().revision.id == second.revision.id, "nothing committed");
    RunOut b = runStudio({"studio", "critique", "run", "--project", "p"}, song.host);
    EXPECT(b.code == 0 && b.result()["report"].dump() == ra["report"].dump(), "two runs give byte-identical reports");
    EXPECT(b.result()["id"].asString() != ra["id"].asString(), "two records with distinct ids");

    // --revision of an older revision.
    RunOut old = runStudio({"studio", "critique", "run", "--revision", first.revision.id.str(), "--project", "p", "--dry-run"}, song.host);
    EXPECT(old.code == 0 && old.result()["revision"].asString() == first.revision.id.str() &&
               old.result()["report"].dump() == studioReport(first.envelope.score) && !old.result()["recorded"].asBool(),
           "the older revision's critique, dry run not recorded " + describe(old));
    EXPECT(old.result()["report"].dump() != ra["report"].dump(), "the two revisions' reports differ");
    RunOut bad = runStudio({"studio", "critique", "run", "--revision", "nonsense", "--project", "p"}, song.host);
    EXPECT(bad.code == 2 && bad.errCode() == "ws.service.revision", "malformed revision exits 2 " + describe(bad));
    bad = runStudio({"studio", "critique", "run", "--revision", "rev_00000000-0000-0000-0000-000000000000", "--project", "p"}, song.host);
    EXPECT(bad.code == 2 && bad.errCode() == "ws.service.revision", "unknown revision exits 2 " + describe(bad));
    bad = runStudio({"studio", "critique", "run", "--critic", "loud", "--project", "p"}, song.host);
    EXPECT(bad.code == 2 && bad.errCode() == "studio.usage.params", "unknown critic exits 2 (catalog parameter check) " + describe(bad));
    bad = runStudio({"studio", "critique", "run", "--provider", "mock:x.json", "--project", "p"}, song.host);
    EXPECT(bad.code == 2 && bad.errCode() == "studio.usage.critic", "independent with --provider exits 2 " + describe(bad));
    bad = runStudio({"studio", "critique", "run", "--role", "bass_specialist", "--project", "p"}, song.host);
    EXPECT(bad.code == 2 && bad.errCode() == "studio.usage.critic", "independent with --role exits 2 " + describe(bad));

    // An empty song: a check that ran (exit 0) with the critic's error in the report.
    {
        Song empty;
        empty.commit(mg::Composition{}, "empty");
        RunOut e = runStudio({"studio", "critique", "run", "--project", "p"}, empty.host);
        EXPECT(e.code == 0 && e.result()["findings"].asInt() == 0, "an empty song exits 0 with 0 findings " + describe(e));
        EXPECT(e.result()["report"].dump() == studioReport(empty.head().envelope.score), "empty-song report equals the studio's");
    }

    // A large report (more than an event payload's 16 KiB) is stored as a blob and shown whole.
    {
        Song big;
        mg::Composition c = seed(0);
        for (int bar = 8; bar < 96; ++bar)
            for (int i = 0; i < 8; ++i) {
                mg::Note n;
                n.id = c.allocateId();
                n.start = bar * 1920 + i * 240;
                n.duration = 240;
                n.pitch = 48 + ((bar * 7 + i * 5) % 31);
                n.velocity = 30 + ((bar * 13 + i * 11) % 97);
                c.tracks[0].notes.push_back(n);
            }
        big.commit(c, "long");
        RunOut l = runStudio({"studio", "critique", "run", "--project", "p"}, big.host);
        EXPECT(l.code == 0 && l.result()["report"].dump().size() > 16384, "a report over 16 KiB is recorded " + describe(l).substr(0, 300) + " size " +
                                                                               std::to_string(l.result()["report"].dump().size()));
        RunOut ls = runStudio({"studio", "critique", "show", l.result()["id"].asString(), "--project", "p"}, big.host);
        EXPECT(ls.code == 0 && ls.result()["report"].dump() == l.result()["report"].dump(), "the large report is shown whole");
    }

    // US2: the role critic on the mock provider.
    const auto before = song.head();
    RunOut r = runStudio({"studio", "critique", "run", "--critic", "role", "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.critique.provider_required", "role critic without --provider exits 7 " + describe(r));
    r = runStudio({"studio", "critique", "run", "--critic", "role", "--provider", "offline", "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.critique.provider_required", "--provider offline exits 7 " + describe(r));
    // MG-1459: local:qwen is now the local critic (mode local); any other local provider is still refused here.
    r = runStudio({"studio", "critique", "run", "--critic", "role", "--provider", "local:other", "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.provider.unavailable_in_cli", "a local provider exits 7 " + describe(r));
    r = runStudio({"studio", "critique", "run", "--critic", "role", "--role", "nosuch", "--provider", "offline", "--project", "p"}, song.host);
    EXPECT(r.code == 2 && r.errCode() == "studio.usage.role", "an unknown role exits 2 " + describe(r));

    auto script = mockScript(dir / "commentary.mock.json", "Bar 6 carries the loudest notes; the melody jumps up in bar 6.");
    RunOut role = runStudio({"studio", "critique", "run", "--critic", "role", "--provider", "mock:" + script.generic_string(), "--project", "p"}, song.host);
    EXPECT(role.code == 0, "mock role critic exits 0 " + describe(role));
    const Json& rr = role.result();
    EXPECT(rr["state"].asString() == "staged" && rr["critic"].asString() == "role" && rr["role"].asString() == "independent_critic", "staged role critique");
    EXPECT(rr["provenance"]["provider_class"].asString() == "mock" && rr["provenance"]["is_mock"].asBool() && !rr["provenance"]["live"].asBool() &&
               rr["provenance"]["cost_usd"].asDouble() == 0.0 && rr["provenance"]["calls"].asInt() == 1,
           "labelled mock, 0 USD, one call");
    EXPECT(rr["report"]["commentary"].asString().find("loudest") != std::string::npos, "the commentary is added");
    {
        Json withoutCommentary = rr["report"];
        withoutCommentary["commentary"] = "";
        EXPECT(withoutCommentary["findings"].dump() == ra["report"]["findings"].dump(), "the findings stay the offline measured ones");
    }
    EXPECT(rr["main_unchanged"].asBool() && song.head().revision.id == before.revision.id, "main unchanged by the role critic");

    script = mockScript(dir / "listened.mock.json", "I listened to it and it sounds great by ear.");
    RunOut heard = runStudio({"studio", "critique", "run", "--critic", "role", "--provider", "mock:" + script.generic_string(), "--project", "p"}, song.host);
    EXPECT(heard.code == 0 && heard.result()["report"]["commentary"].asString().empty() &&
               heard.result()["provenance"]["fallback_reason"].asString().find("listening") != std::string::npos,
           "a listening claim drops the commentary with the reason " + describe(heard));

    RunOut listed = runStudio({"studio", "critique", "list", "--project", "p"}, song.host);
    const std::int64_t recordsBefore = listed.result()["count"].asInt();
    script = mockScript(dir / "timeout.mock.json", "never delivered", "timeout");
    RunOut failed = runStudio({"studio", "critique", "run", "--critic", "role", "--provider", "mock:" + script.generic_string(), "--project", "p"}, song.host);
    EXPECT(failed.code == 10 && failed.errCode().rfind("studio.provider.", 0) == 0, "a provider failure exits 10 " + describe(failed));
    EXPECT(failed.result()["provenance"]["calls"].asInt() == 1 && !failed.result()["recorded"].asBool(), "one call, not resent, nothing recorded");
    listed = runStudio({"studio", "critique", "list", "--project", "p"}, song.host);
    EXPECT(listed.result()["count"].asInt() == recordsBefore, "no record after the failure");

    // US3: list and show.
    listed = runStudio({"studio", "critique", "list", "--project", "p"}, song.host);
    EXPECT(listed.code == 0 && listed.result()["count"].asInt() == 4, "four records (two independent, two role) " + describe(listed));
    if (listed.result()["count"].asInt() == 4) {
        EXPECT(listed.result()["critiques"].asArray()[0]["id"].asString() == ra["id"].asString(), "recording order");
        EXPECT(listed.result()["critiques"].asArray()[2]["state"].asString() == "staged", "the role record is staged");
    }
    RunOut onlyRole = runStudio({"studio", "critique", "list", "--critic", "role", "--project", "p"}, song.host);
    EXPECT(onlyRole.result()["count"].asInt() == 2, "--critic role filters");
    RunOut shown = runStudio({"studio", "critique", "show", ra["id"].asString(), "--project", "p"}, song.host);
    EXPECT(shown.code == 0 && shown.result()["report"].dump() == ra["report"].dump() && shown.result()["schema"].asString() == "mg.studio.critique/1",
           "show returns the stored record " + describe(shown));
    RunOut missing = runStudio({"studio", "critique", "show", "evt_nosuch", "--project", "p"}, song.host);
    EXPECT(missing.code == 2 && missing.errCode() == "studio.usage.critique", "an unknown id exits 2 " + describe(missing));
    if (g_failures) return 1;
    std::printf("r6_studio_critique_check: OK run\n");
    return 0;
}

// ---------------- mode spoke (MG-4362 US2) ----------------
// A record names the role that was asked; whether it answered and whether the answer is in the record is said beside it.
int modeSpoke(const fs::path& dir) {
    Song song;
    const auto run = [&](const fs::path& script, bool dry) {
        std::vector<std::string> args{"studio", "critique", "run", "--critic", "role", "--provider", "mock:" + script.generic_string(), "--project", "p"};
        if (dry) args.push_back("--dry-run");
        return runStudio(args, song.host);
    };
    const auto said = [&](const RunOut& r, bool spoke, bool used, const std::string& why, const std::string& what) {
        const Json& j = r.result();
        EXPECT(j["role"].asString() == "independent_critic" && j["spoke"].isBool() && j["spoke"].asBool() == spoke && j["used"].isBool() && j["used"].asBool() == used &&
                   (why.empty() ? j["why_not"].asString().empty() : j["why_not"].asString().find(why) != std::string::npos),
               what + " " + describe(r));
    };
    const fs::path good = mockScript(dir / "good.mock.json", "Bar 6 carries the loudest notes.");
    const fs::path heard = mockScript(dir / "heard.mock.json", "I listened to it and it sounds great by ear.");
    const RunOut used = run(good, false);
    EXPECT(used.code == 0, "the role critic runs " + describe(used));
    said(used, true, true, "", "an answer that is used");
    const RunOut dropped = run(heard, false);
    EXPECT(dropped.code == 0, "a thrown-away answer is recorded " + describe(dropped));
    said(dropped, true, false, "listening", "an answer that is thrown away");
    said(run(good, true), false, false, "dry run", "a dry run");
    const RunOut failed = run(mockScript(dir / "timeout.mock.json", "never delivered", "timeout"), false);
    EXPECT(failed.code == 10, "a failed call exits 10 " + describe(failed));
    said(failed, false, false, "provider failed", "a failed call");
    const RunOut alone = runStudio({"studio", "critique", "run", "--project", "p"}, song.host);
    EXPECT(alone.code == 0 && !alone.result().contains("spoke") && !alone.result().contains("used"), "no role was asked, so nothing is said about one " + describe(alone));

    // A record of before the fields: the same payload without them.
    {
        Json old = Json::object();
        for (const auto& [k, v] : used.result().asObject())
            if (k != "report" && k != "spoke" && k != "used" && k != "why_not" && k != "recorded" && k != "main_head" && k != "main_unchanged") old[k] = v;
        ws::IdGenerator ids;
        const auto id = ids.next<ws::IdKind::Event>().value();
        old["id"] = id.str();
        old["schema"] = "mg.studio.critique/1";
        const auto at = ws::utcNow();
        old["at"] = ws::formatUtc(at);
        auto tx = song.store->write();
        EXPECT(tx.ok() && tx.value()->appendEvent(ws::EventRecord{id, "studio.critique.recorded", used.result()["revision"].asString(), old.dump(), at}).ok() &&
                   tx.value()->commit().ok(),
               "the old record is stored");
    }
    const RunOut list = runStudio({"studio", "critique", "list", "--project", "p"}, song.host);
    std::map<std::string, std::string> byId;
    std::string oldId;
    for (const auto& c : list.result()["critiques"].asArray()) {
        byId[c["id"].asString()] = c["role_answer"].asString();
        if (c["critic"].asString() == "role") oldId = c["id"].asString();  // stored last
        else EXPECT(!c.contains("role_answer"), "the independent critic asks no role");
    }
    EXPECT(byId.size() == 4, "four records " + describe(list));
    EXPECT(byId[used.result()["id"].asString()] == "used", "list: used");
    EXPECT(byId[dropped.result()["id"].asString()].rfind("not used: ", 0) == 0, "list: not used " + byId[dropped.result()["id"].asString()]);
    EXPECT(byId[oldId] == "not known", "an old record says not known, never no: " + byId[oldId]);
    const RunOut shown = runStudio({"studio", "critique", "show", dropped.result()["id"].asString(), "--project", "p"}, song.host);
    EXPECT(shown.code == 0 && shown.result()["role_answer"].asString().rfind("not used: ", 0) == 0, "show says it too " + describe(shown));
    if (g_failures) return 1;
    std::printf("r6_studio_critique_check: OK spoke\n");
    return 0;
}

// ---------------- mode cli (midigenesis_ws) ----------------
std::string quoteArg(const std::string& s) {
    std::string o = "\"";
    for (char ch : s) {
        if (ch == '"') o += "\\\"";
        else o += ch;
    }
    return o + "\"";
}

struct Proc {
    int exit = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
};

Proc runProc(const std::string& exe, const std::vector<std::string>& args, const fs::path& errFile) {
    std::string cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);
    Proc r;
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + " 2>" + quoteArg(errFile.string()) + "\"").c_str(), "rb");
#else
    FILE* p = popen((cmd + " 2>" + quoteArg(errFile.string())).c_str(), "r");
#endif
    if (!p) return r;
    char buf[8192];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) r.out.append(buf, n);
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int s = pclose(p);
    r.exit = WIFEXITED(s) ? WEXITSTATUS(s) : -1;
#endif
    r.err = readFile(errFile);
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

int modeCli(const std::string& wsExe, const fs::path& work, const fs::path& transcriptFile) {
    if (wsExe == "none" || !fs::exists(wsExe)) {
        std::printf("skip: midigenesis_ws is not built in this configuration (Qt-free core build)\n");
        std::printf("r6_studio_critique_check: OK cli\n");
        return 0;
    }
    const fs::path project = work / "song";
    const fs::path errFile = work / "stderr.txt";
    std::ostringstream transcript;
    transcript << "# cli.r6_studio_critique transcript (MG-731): command -> exit, ok, error code / critic, state, findings\n";
    auto step = [&](const std::string& label, std::vector<std::string> args, int want, const std::string& wantCode = {}) {
        args.push_back("--json");
        const Proc r = runProc(wsExe, args, errFile);
        const std::string code = r.env["error"]["code"].asString();
        const Json& res = r.env["result"];
        transcript << label << " -> exit " << r.exit << ", ok " << (r.env["ok"].asBool() ? "true" : "false") << ", "
                   << (code.empty() ? res["critic"].asString() + " " + res["state"].asString() + " findings " + std::to_string(res["findings"].asInt()) : code)
                   << "\n";
        EXPECT(r.parsed && r.exit == want, label + ": exit " + std::to_string(r.exit) + " want " + std::to_string(want) + " " + r.out.substr(0, 400));
        if (!wantCode.empty()) EXPECT(code == wantCode, label + ": code " + code + " want " + wantCode);
        return r;
    };
    const fs::path songFile = work / "seed.mgproj";
    EXPECT(mg::saveProject(songFile.string(), seed(0)).ok(), "write the seed song");
    EXPECT(runProc(wsExe, {"import", songFile.generic_string(), "--into", project.generic_string(), "--format", "mgproj", "--title", "critique cli"},
                   errFile)
                   .exit == 0,
           "import the seed song into a project");
    const std::string pj = project.generic_string();
    auto snap = step("snapshot", {"studio", "snapshot", "--project", pj}, 0);
    const std::string head = snap.env["result"]["revision"].asString();
    auto a = step("critique run", {"studio", "critique", "run", "--project", pj}, 0);
    auto b = step("critique run again", {"studio", "critique", "run", "--project", pj}, 0);
    EXPECT(a.env["result"]["report"].dump() == b.env["result"]["report"].dump(), "byte-identical reports across processes");
    EXPECT(a.env["result"]["basis"].asString() == "diagnostic, not quality", "basis");
    step("critique run --critic role without --provider", {"studio", "critique", "run", "--critic", "role", "--project", pj}, 7,
         "studio.critique.provider_required");
    const auto script = mockScript(work / "commentary.mock.json", "Bar 6 has the loudest notes.");
    auto role = step("critique run --critic role --provider mock",
                     {"studio", "critique", "run", "--critic", "role", "--provider", "mock:" + script.generic_string(), "--project", pj}, 0);
    EXPECT(role.env["result"]["state"].asString() == "staged" && role.env["result"]["provenance"]["provider_class"].asString() == "mock", "staged, mock");
    auto list = step("critique list", {"studio", "critique", "list", "--project", pj}, 0);
    EXPECT(list.env["result"]["count"].asInt() == 3, "three durable records");
    EXPECT(a.env["result"]["findings"].asInt() > 0, "the seed song has measured findings");
    auto shown = step("critique show", {"studio", "critique", "show", a.env["result"]["id"].asString(), "--project", pj}, 0);
    EXPECT(shown.env["result"]["report"].dump() == a.env["result"]["report"].dump(), "the stored report equals the printed one");
    step("critique show unknown", {"studio", "critique", "show", "evt_nosuch", "--project", pj}, 2, "studio.usage.critique");
    auto after = step("snapshot after", {"studio", "snapshot", "--project", pj}, 0);
    EXPECT(after.env["result"]["revision"].asString() == head, "main unchanged");
    writeFile(transcriptFile, transcript.str());
    if (g_failures) return 1;
    std::printf("r6_studio_critique_check: OK cli\n");
    return 0;
}


// ---------------- mode local (MG-1459) ----------------
struct LocalStandIn {
    std::vector<st::LocalModelCall> calls;
    std::vector<st::LocalModelOutcome> replies;
};

int modeLocal(const fs::path& dir) {
    const fs::path storePath = dir / "consent-store.json";
    EXPECT(mg::platform::setEnv(ws::kConsentStoreEnv, mg::pathToUtf8(storePath)), "scratch consent store");
    const std::string model = "qwen/qwen3.8-27b";
    Song song;
    auto standIn = std::make_shared<LocalStandIn>();
    st::Host host = song.host;
    host.localModel = [standIn](const st::LocalModelCall& c) -> st::LocalModelOutcome {
        standIn->calls.push_back(c);
        if (standIn->replies.empty()) return {mg::Result<st::LocalModelReply>::fail("studio.provider.failed", "stand-in: connection refused"), false, false, {}};
        auto r = standIn->replies.front();
        standIn->replies.erase(standIn->replies.begin());
        return r;
    };
    const auto events = [&] {
        RunOut l = runStudio({"studio", "critique", "list", "--project", "p"}, host);
        return l.result()["count"].asInt();
    };
    const std::vector<std::string> base = {"studio", "critique", "run", "--provider", "local:qwen", "--project", "p"};
    auto with = [&](std::vector<std::string> extra) {
        auto a = base;
        a.insert(a.end(), extra.begin(), extra.end());
        return a;
    };

    // No consent: refused (8), the host is never called, nothing recorded.
    RunOut r = runStudio(base, host);
    EXPECT(r.code == 8 && r.errCode() == "studio.consent.required", "no consent: exit 8 " + describe(r));
    EXPECT(standIn->calls.empty() && events() == 0, "no consent: no call, nothing recorded");

    ws::ConsentStoreFile store(storePath);
    EXPECT(store.recordProvider("openai-compatible@127.0.0.1:1234", "http://127.0.0.1:1234", model, "studio", ws::utcNow(), "recorded", {},
                                ws::kLocalConsentTextVersion).ok(), "grant the default endpoint");
    EXPECT(store.recordProvider("openai-compatible@192.0.2.1:1234", "http://192.0.2.1:1234", model, "studio", ws::utcNow(), "recorded", {},
                                ws::kLocalConsentTextVersion).ok(), "grant a non-loopback endpoint");

    // Not loopback: refused (7) before the host is called.
    r = runStudio(with({"--endpoint", "http://192.0.2.1:1234"}), host);
    EXPECT(r.code == 7 && r.errCode() == "studio.provider.not_loopback", "not loopback: exit 7 " + describe(r));
    EXPECT(standIn->calls.empty(), "not loopback: no call");

    // A host without network code (the Qt-free mg_studio): refused (7).
    r = runStudio(base, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.host.no_local_model", "no network code: exit 7 " + describe(r));

    // Usage: local-only options without local:qwen; the independent critic with local:qwen; other local names.
    r = runStudio({"studio", "critique", "run", "--endpoint", "http://127.0.0.1:1234", "--project", "p"}, host);
    EXPECT(r.code == 2 && r.errCode() == "studio.usage.local_option", "endpoint without local:qwen: exit 2 " + describe(r));
    r = runStudio(with({"--critic", "independent"}), host);
    EXPECT(r.code == 2 && r.errCode() == "studio.usage.critic", "independent with local:qwen: exit 2 " + describe(r));
    r = runStudio({"studio", "critique", "run", "--critic", "role", "--provider", "local:other", "--project", "p"}, host);
    EXPECT(r.code == 7 && r.errCode() == "studio.provider.unavailable_in_cli", "local:other: exit 7 " + describe(r));
    EXPECT(standIn->calls.empty() && events() == 0, "usage refusals: no call, nothing recorded");

    // Dry run: every check, nothing sent or recorded.
    r = runStudio(with({"--dry-run"}), host);
    EXPECT(r.code == 0 && !r.result()["recorded"].asBool() && standIn->calls.empty(), "dry run: exit 0, no call " + describe(r));

    // Unreachable (nothing sent): unavailable (7), one attempt only, nothing recorded, no other provider.
    r = runStudio(base, host);
    EXPECT(r.code == 7 && r.errCode() == "studio.provider.unavailable", "unreachable: exit 7 studio.provider.unavailable " + describe(r));
    EXPECT(standIn->calls.size() == 1 && events() == 0, "unreachable: one attempt, nothing recorded");
    EXPECT(r.result()["provenance"]["provider_class"].asString() == "local" && !r.result()["provenance"]["sent"].asBool() &&
               !r.result()["provenance"]["remote"].asBool(),
           "unreachable: local, not sent, not remote " + describe(r));

    // Sent, then the server failed: a provider error (10), not retried, nothing recorded.
    standIn->replies.push_back({mg::Result<st::LocalModelReply>::fail("studio.provider.failed", "stand-in: HTTP 503"), true, false, "ab"});
    r = runStudio(base, host);
    EXPECT(r.code == 10 && r.errCode() == "studio.provider.failed", "failed after sending: exit 10 " + describe(r));
    EXPECT(standIn->calls.size() == 2 && events() == 0, "failed after sending: one call, nothing recorded");

    // Success: one call to the default endpoint and model; a staged critique with the offline findings.
    Json body = Json::object();
    body["commentary"] = "The melody leaps in bar 6; the bass stays low.";
    standIn->replies.push_back({st::LocalModelReply{body.dump(), false}, true, false, "cd"});
    r = runStudio(base, host);
    EXPECT(r.code == 0, "success: exit 0 " + describe(r));
    EXPECT(standIn->calls.size() == 3 && standIn->calls.back().endpoint == "http://127.0.0.1:1234" && standIn->calls.back().request.model == model,
           "success: one call to the default endpoint and model");
    const Json& res = r.result();
    EXPECT(res["critic"].asString() == "role" && res["state"].asString() == "staged" && res["recorded"].asBool(), "success: staged role critique recorded");
    EXPECT(res["report"]["findings"].dump() == Json::parse(studioReport(song.head().envelope.score)).value()["findings"].dump(),
           "success: the findings are the offline measured ones");
    const Json& pv = res["provenance"];
    EXPECT(pv["provider_class"].asString() == "local" && !pv["is_mock"].asBool() && !pv["remote"].asBool() && pv["cost_usd"].asDouble() == 0 &&
               pv["sent"].asBool() && pv["endpoint"].asString() == "http://127.0.0.1:1234" && pv["model"].asString() == model && pv["calls"].asInt() == 1,
           "success: provenance local, sent, 0 USD " + pv.dump());
    EXPECT(events() == 1, "success: one critique recorded");

    // MG-4291: a comment that repeats the findings carries no mark; a value said for a bar where it was not measured does.
    // The song has no sections, so only the bars of the findings can tell the two apart.
    const auto claim = [](const Json& f, std::int64_t by) {
        const std::int64_t first = f["bar"].asInt() + by, last = first + f["bars"].asInt() - 1;
        char value[32];
        std::snprintf(value, sizeof value, "%.3f", f["value"].asDouble());
        return f["metric"].asString() + " is " + value + " in bars " + std::to_string(first) + "-" + std::to_string(last) + ".";
    };
    const auto comment = [&](const std::string& text) {
        Json b = Json::object();
        b["commentary"] = text;
        standIn->replies.push_back({st::LocalModelReply{b.dump(), false}, true, false, "ef"});
        return runStudio(base, host);
    };
    const Json findings = res["report"]["findings"];
    std::string faithful;
    std::int64_t claims = 0;
    for (const Json& f : findings.asArray())
        if (faithful.size() + claim(f, 0).size() < 480) {
            faithful += (faithful.empty() ? "" : " ") + claim(f, 0);
            ++claims;
        }
    EXPECT(claims >= 3, "the song has findings to comment on");
    RunOut good = comment(faithful);
    EXPECT(good.code == 0 && good.result()["commentary_check"]["supported"].asInt() == claims && good.result()["commentary_check"]["contradicted"].asInt() == 0,
           "true comment: every statement supported " + good.result()["commentary_check"].dump());
    EXPECT(good.result()["report"]["commentary_check"]["marked"].asString() == faithful, "true comment: no mark");
    const std::string moved = claim(findings.asArray().front(), 100);
    RunOut wrong = comment(faithful + " " + moved);
    EXPECT(wrong.result()["report"]["commentary_check"]["marked"].asString() == faithful + " " + moved + " [contradicted: locator]",
           "moved statement: the only mark " + wrong.result()["report"]["commentary_check"]["marked"].asString());
    // The stored critique shows the same marks and names the checker that made them.
    RunOut shown = runStudio({"studio", "critique", "show", wrong.result()["id"].asString(), "--project", "p"}, host);
    EXPECT(shown.code == 0 && shown.result()["report"].dump() == wrong.result()["report"].dump() && shown.result()["report"]["checker_version"].asInt() == 2,
           "the stored critique keeps its marks and names checker version 2 " + describe(shown));

    mg::platform::setEnv(ws::kConsentStoreEnv, "");
    if (g_failures) return 1;
    std::printf("r6_studio_critique_check: OK local\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_critique_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    std::error_code ec;
    try {
        if (mode == "run" && argc == 3) {
            const fs::path dir = fs::path(argv[2]) / mode;
            fs::remove_all(dir, ec);
            fs::create_directories(dir, ec);
            return modeRun(dir);
        }
        if (mode == "spoke" && argc == 3) {
            const fs::path dir = fs::path(argv[2]) / mode;
            fs::remove_all(dir, ec);
            fs::create_directories(dir, ec);
            return modeSpoke(dir);
        }
        if (mode == "local" && argc == 3) {
            const fs::path dir = fs::path(argv[2]) / mode;
            fs::remove_all(dir, ec);
            fs::create_directories(dir, ec);
            return modeLocal(dir);
        }
        if (mode == "cli" && argc == 5) {
            const fs::path work = argv[3];
            fs::remove_all(work, ec);
            fs::create_directories(work, ec);
            return modeCli(argv[2], work, argv[4]);
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: r6_studio_critique_check run <scratch> | spoke <scratch> | local <scratch> | cli <midigenesis_ws|none> <work> <transcript>\n");
    return 2;
}
