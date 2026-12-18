// MG-3659: the per-song factory record in the Qt-free core. Write-once header; a crash after the send leaves an
// uncertain record; failure digests; every planted fault is caught with its code (unrecorded hand edit, unnamed file,
// deleted, reordered, edited and cut events, override without a rule, bad path, secret); the study rule refuses
// smoke and mock records. Synthetic data in a scratch folder under the working directory; no model, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_record.h"

using namespace mg;
using namespace mg::factory;
namespace fs = std::filesystem;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_record_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

const std::string kHash(64, 'a');
const std::string kHash2(64, 'b');

Json header(const std::string& purpose, bool mock) {
    Json h = Json::object();
    h["schema"] = kSongSchema;
    h["run_id"] = "run-test";
    h["cell"] = 1;
    h["purpose"] = purpose;
    h["mock"] = mock;
    Json b = Json::object();
    b["version"] = "0.0.0-test";
    b["commit"] = "0000000";
    h["build"] = b;
    Json br = Json::object();
    br["sha256"] = kHash;
    br["seed"] = "7";
    h["brief"] = br;
    Json p = Json::object();
    p["schema"] = "mg.factory.prompt/1";
    p["sha256"] = kHash2;
    h["prompt"] = p;
    Json a = Json::object();
    a["label"] = "cli x funk-chart3@1";
    a["route"] = "cli";
    a["model"] = "test-model";
    a["effort"] = "default";
    a["tools"] = "none";
    h["arm"] = a;
    Json c = Json::object();
    c["version"] = "0.0.0";
    c["flags"] = Json::array();
    c["argv_sha256"] = kHash;
    c["auth_mode"] = "subscription";
    h["cli"] = c;
    h["consent"] = "consent-test-1";
    Json cr = Json::object();
    cr["utc"] = "2026-12-17T20:00:00Z";
    cr["est"] = "2026-12-17T15:00:00-05:00";
    h["created"] = cr;
    return h;
}

EventInput ev(const std::string& kind, std::vector<std::string> files = {}) {
    EventInput e;
    e.kind = kind;
    e.authorKind = "tool";
    e.author = "test";
    e.authorVersion = "1";
    e.reason = "test";
    e.files = std::move(files);
    e.utc = "2026-12-17T20:01:00Z";
    return e;
}

void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool has(const RecordCheck& c, const std::string& code) {
    for (const auto& p : c.problems)
        if (p.code == code) return true;
    return false;
}

Json sendData() {
    Json d = Json::object();
    d["attempt"] = "first";
    d["user_sha256"] = kHash;
    d["system_sha256"] = kHash2;
    return d;
}

// A record with header, send, ok result and a chart step; returns its folder.
fs::path goodSong(const fs::path& root, const std::string& name) {
    const fs::path d = root / name;
    fs::remove_all(d);
    writeHeader(d.string(), header("study", false));
    auto s = ev("send");
    s.data = sendData();
    appendEvent(d.string(), s);
    put(d / "reply.txt", "BEGIN CHART\nEND CHART\n");
    auto r = ev("result", {"reply.txt"});
    r.data["outcome"] = "ok";
    r.data["reply_sha256"] = sha256Hex(std::string("BEGIN CHART\nEND CHART\n"));
    appendEvent(d.string(), r);
    put(d / "chart.txt", "SONG \"x\"\n");
    auto st = ev("step", {"chart.txt"});
    st.data["name"] = "chart";
    st.data["input_sha256"] = r.data["reply_sha256"];
    st.data["output_sha256"] = sha256Hex(std::string("SONG \"x\"\n"));
    appendEvent(d.string(), st);
    return d;
}

std::vector<std::string> lines(const fs::path& p) {
    std::vector<std::string> out;
    std::istringstream in(readText(p));
    for (std::string l; std::getline(in, l);) out.push_back(l);
    return out;
}
void writeLines(const fs::path& p, const std::vector<std::string>& ls) {
    std::string t;
    for (const auto& l : ls) t += l + "\n";
    put(p, t);
}

int run() {
    const fs::path root = fs::current_path() / "factory_record_check";
    fs::remove_all(root);

    // Write-once header and the pre-send state.
    const fs::path a = root / "a";
    auto h = writeHeader(a.string(), header("study", false));
    CHECK(h);
    const std::string first = readText(a / kRecordFile);
    auto again = writeHeader(a.string(), header("smoke", false));
    CHECK(!again && again.error().code == "factory.record_exists" && readText(a / kRecordFile) == first);
    CHECK(checkRecord(a.string()).state == "planned" && checkRecord(a.string()).problems.empty());
    auto s = ev("send");
    s.data = sendData();
    CHECK(appendEvent(a.string(), s));
    // A crash here: the record reads uncertain and passes.
    auto ca = checkRecord(a.string());
    CHECK(ca.state == "uncertain" && ca.problems.empty() && ca.events == 1);
    auto twice = appendEvent(a.string(), s);
    CHECK(!twice && twice.error().code == "factory.record_chain");
    // A failed result needs its digest.
    auto bad = ev("result");
    bad.data["outcome"] = "timeout";
    CHECK(!appendEvent(a.string(), bad));
    Json f = Json::object();
    f["code"] = "cli.timeout";
    f["stream_sha256"] = kHash;
    f["partial_sha256"] = std::string(kAbsent);
    f["stderr_sha256"] = kHash2;
    bad.data["failure"] = f;
    CHECK(appendEvent(a.string(), bad));
    CHECK(checkRecord(a.string()).state == "failed");
    {  // MG-3675 FR-006: an uncertain outcome reads uncertain, never failed (it may have reached the provider)
        const fs::path u = root / "u";
        CHECK(writeHeader(u.string(), header("study", false)));
        auto us = ev("send");
        us.data = sendData();
        CHECK(appendEvent(u.string(), us));
        auto ur = bad;
        ur.data["outcome"] = "uncertain";
        CHECK(appendEvent(u.string(), ur));
        CHECK(checkRecord(u.string()).state == "uncertain");
    }
    // A rerun is attempt n+1 with its parent.
    auto re = ev("send");
    re.data = sendData();
    re.data["attempt"] = "repair-1";
    CHECK(!appendEvent(a.string(), re));  // no parent
    re.data["parent"] = kHash;
    CHECK(appendEvent(a.string(), re));
    auto rv = ev("result");
    rv.data["outcome"] = "ok";
    rv.data["reply_sha256"] = kHash;
    CHECK(appendEvent(a.string(), rv));
    CHECK(checkRecord(a.string()).state == "replied");
    auto rev = ev("send");
    rev.data = sendData();
    rev.data["attempt"] = "revise-1";
    rev.data["parent"] = kHash;
    CHECK(!appendEvent(a.string(), rev));  // no critic
    // Override needs a rule; decision and state.
    auto o = ev("override");
    CHECK(!appendEvent(a.string(), o));
    o.data["rule"] = "likeness";
    CHECK(appendEvent(a.string(), o));
    auto stt = ev("state");
    stt.data["value"] = "delivered";
    stt.data["reasons"] = Json::array();
    CHECK(appendEvent(a.string(), stt));
    CHECK(checkRecord(a.string()).state == "delivered" && checkRecord(a.string()).problems.empty());
    // Bad paths and secrets are refused when written.
    CHECK(!appendEvent(a.string(), ev("hand_edit", {"../x.txt"})));
    CHECK(!appendEvent(a.string(), ev("hand_edit", {"record.json"})));
    auto sec = ev("decision");
    sec.data["rule"] = "note";
    sec.data["value"] = "api key=" + std::string(48, 'Q');
    auto sr = appendEvent(a.string(), sec);
    CHECK(!sr && sr.error().code == "factory.record_secret");
    sec.data["value"] = "uses sk-ant-abc";
    CHECK(!appendEvent(a.string(), sec));
    Json hs = header("study", false);
    hs["api_note"] = "token: " + std::string(45, 'z');
    auto hw = writeHeader((root / "secret").string(), hs);
    CHECK(!hw && hw.error().code == "factory.record_secret");

    // A clean song passes, and each planted fault is caught.
    const fs::path g = goodSong(root, "good");
    CHECK(checkRecord(g.string()).problems.empty() && checkRecord(g.string()).state == "replied");
    put(g / "chart.txt", "SONG \"edited by hand\"\n");
    CHECK(has(checkRecord(g.string()), "factory.record_mismatch"));
    auto he = ev("hand_edit", {"chart.txt"});
    he.authorKind = "person";
    he.author = "tester";
    he.authorVersion.clear();
    he.reason = "fix a typo";
    CHECK(appendEvent(g.string(), he));  // recording the edit closes the mismatch
    CHECK(checkRecord(g.string()).problems.empty());

    const fs::path u = goodSong(root, "unnamed");
    put(u / "extra.mid", "MThd");
    CHECK(has(checkRecord(u.string()), "factory.record_unrecorded"));

    const fs::path del = goodSong(root, "deleted");
    auto ls = lines(del / kEventsFile);
    ls.erase(ls.begin() + 1);
    writeLines(del / kEventsFile, ls);
    CHECK(has(checkRecord(del.string()), "factory.record_chain"));

    const fs::path ord = goodSong(root, "reordered");
    ls = lines(ord / kEventsFile);
    std::swap(ls[1], ls[2]);
    writeLines(ord / kEventsFile, ls);
    CHECK(has(checkRecord(ord.string()), "factory.record_chain"));

    const fs::path ed = goodSong(root, "edited");
    ls = lines(ed / kEventsFile);
    const auto at = ls[0].find("\"reason\":\"test\"");
    CHECK(at != std::string::npos);
    ls[0].replace(at, 15, "\"reason\":\"tset\"");
    writeLines(ed / kEventsFile, ls);
    CHECK(has(checkRecord(ed.string()), "factory.record_chain"));
    CHECK(!appendEvent(ed.string(), ev("rerender")));  // never append to a broken log

    const fs::path cut = goodSong(root, "cut");
    std::string t = readText(cut / kEventsFile);
    put(cut / kEventsFile, t.substr(0, t.size() - 10));
    CHECK(has(checkRecord(cut.string()), "factory.record_chain"));

    // A secret planted into the log after writing is reported by the check (SC-001).
    const fs::path sp = goodSong(root, "planted-secret");
    ls = lines(sp / kEventsFile);
    const auto r0 = ls[0].find("\"reason\":\"test\"");
    CHECK(r0 != std::string::npos);
    ls[0].replace(r0, 15, "\"reason\":\"sk-ant-planted\"");
    writeLines(sp / kEventsFile, ls);
    CHECK(has(checkRecord(sp.string()), "factory.record_secret"));

    // The study rule.
    CHECK(checkRecord(g.string(), true).problems.empty());
    const fs::path sm = root / "smoke";
    CHECK(writeHeader(sm.string(), header("smoke", false)));
    CHECK(checkRecord(sm.string()).problems.empty() && has(checkRecord(sm.string(), true), "factory.record_not_study"));
    for (const char* purpose : {"pilot", "dev"}) {
        const fs::path pd = root / purpose;
        CHECK(writeHeader(pd.string(), header(purpose, false)));
        CHECK(has(checkRecord(pd.string(), true), "factory.record_not_study"));
    }
    const fs::path mk = root / "mock";
    CHECK(writeHeader(mk.string(), header("study", true)));
    CHECK(has(checkRecord(mk.string(), true), "factory.record_not_study"));

    // Header schema and time helpers.
    Json noRoute = header("study", false);
    noRoute["arm"]["route"] = "web";
    CHECK(!validateHeader(noRoute));
    CHECK(estOf("2026-01-01T03:00:00Z") == "2025-12-31T22:00:00-05:00");
    CHECK(pathProblem("a/b.txt").empty() && !pathProblem("/abs").empty());
    fs::remove_all(root);
    return 0;
}

}  // namespace

MG_TEST_MAIN(factory_record_check) {
    if (int rc = run()) return rc;
    std::printf("factory_record_check: OK\n");
    return 0;
}
