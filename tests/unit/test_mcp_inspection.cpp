// MG-186 read-only inspection tools: score.summary|sections|notes|harmony|motifs over a session project or candidate,
// metrics.catalog and engines.search over the built-in registries. Oracle: the score compiled independently in this test
// (mgl::parseAny + mgl::compile with the workspace's default seed) and the registries themselves. Acceptance: schema validation
// (>= 12 refusals), paging (pages concatenate to the full list), bounded context (every result <= 256 KiB), read-only (revisions,
// candidates and open projects unchanged).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cctype>
#include <set>
#include <string>
#include <vector>

#include "../support/mcp_test_support.h"
#include "../support/mcp_workspace_fixture.h"
#include "../../src/mcp/tools/tool_support.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

std::string bigPlan() {
    std::string t = mgtest::readText(std::string(MG_FIXTURE_DIR) + "/mgl/text/reference_plan.mgl");
    t += "\nTRACK ARP { ENGINE arp_up; FOLLOW HARMONY; REGISTER C4..C6 }\n";
    t += "TRACK ARP2 { ENGINE arp_down; FOLLOW HARMONY; REGISTER C3..C5 }\n";
    t += "TRACK DRUMS { ENGINE drums_breakbeat }\n";
    return t;
}

Composition oracle(const std::string& text) {
    auto p = mgl::parseAny(text);
    if (!p.ok()) throw std::runtime_error("oracle parse failed");
    auto c = mgl::compile(*p.document);
    if (!c.ok()) throw std::runtime_error("oracle compile failed");
    return *c.composition;
}

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

const Track* trackNamed(const Composition& c, const std::string& n) {
    for (const auto& t : c.tracks)
        if (t.name == n) return &t;
    return nullptr;
}

std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

}  // namespace

class TestMcpInspection : public QObject {
    Q_OBJECT
private slots:
    void toolsRegisteredReadOnly();
    void summaryMatchesScore();
    void sectionsHarmonyMotifsMatch();
    void notesPagingConcatenates();
    void candidateView();
    void schemaValidationRefusals();
    void boundedContext();
    void readOnlyInvariance();
    void typedErrors();
    void engineSearchMatchesRegistry();
    void metricCatalogMatchesRegistry();
    void textCutAndSizeGuard();
};

void TestMcpInspection::textCutAndSizeGuard() {
    namespace sp = mcp::support;
    QCOMPARE(sp::clip("short"), std::string("short"));
    const std::string longAscii(2000, 'x');
    const std::string cut = sp::clip(longAscii);
    QCOMPARE(cut.size(), mcp::kMaxToolTextBytes);
    QVERIFY(cut.ends_with("..."));
    // a 2-byte UTF-8 sequence straddling the cut is dropped whole, never split
    std::string utf8(mcp::kMaxToolTextBytes - 4, 'a');
    for (int i = 0; i < 10; ++i) utf8 += "\xC3\xA9";
    const std::string u = sp::clip(utf8);
    QVERIFY(u.size() <= mcp::kMaxToolTextBytes && u.ends_with("..."));
    const std::string body = u.substr(0, u.size() - 3);
    QVERIFY((static_cast<unsigned char>(body.back()) & 0xC0) != 0xC0);  // does not end in a lead byte
    QVERIFY(body.back() == 'a' || (static_cast<unsigned char>(body.back()) == 0xA9));
    // result guard
    Json small = Json::object();
    small["x"] = Json(1);
    QVERIFY(!sp::ok(small).isError);
    Json big = Json::object();
    big["x"] = Json(std::string(mcp::kMaxToolResultBytes, 'y'));
    auto refused = sp::ok(big);
    QVERIFY(refused.isError);
    QVERIFY(refused.text.find("mcp.inspect.too_large") != std::string::npos);
}

void TestMcpInspection::toolsRegisteredReadOnly() {
    const auto reg = mcp::builtinRegistry();
    for (const char* n : {"score.summary", "score.sections", "score.notes", "score.harmony", "score.motifs", "metrics.catalog", "engines.search"}) {
        const auto* t = reg.find(n);
        QVERIFY2(t != nullptr, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        for (const auto& c : t->capabilities) QVERIFY(c == "score.read" || c == "workspace.session" || c == "catalog.read");
        QVERIFY(!mcp::containsForbiddenToken(t->name));
    }
}

void TestMcpInspection::summaryMatchesScore() {
    const std::string text = bigPlan();
    mgtest::McpWorkspaceFixture f({{"ref.mgl", text}});
    const auto o = f.open("ref.mgl");
    const Composition c = oracle(text);
    auto r = f.call("score.summary", target(o));
    QVERIFY2(!r.isError, r.text.c_str());
    const Json& s = r.structured;
    QCOMPARE(s["revision"].asString(), o.revision);
    QCOMPARE(s["title"].asString(), c.title);
    QCOMPARE(s["key"]["tonic"].asString(), std::string("D"));
    QCOMPARE(s["key"]["scale"].asString(), c.key.scale);
    QCOMPARE(s["ppq"].asInt(), static_cast<std::int64_t>(c.timeMap.ppq()));
    QCOMPARE(s["bars"].asInt(), static_cast<std::int64_t>(c.totalBars()));
    QCOMPARE(s["end_tick"].asInt(), static_cast<std::int64_t>(c.endTick()));
    QCOMPARE(s["meter"]["numerator"].asInt(), std::int64_t{4});
    QCOMPARE(s["bpm"].asDouble(), 128.0);
    QCOMPARE(s["candidate"].asBool(true), false);
    std::int64_t notes = 0;
    for (const auto& t : c.tracks) notes += static_cast<std::int64_t>(t.notes.size());
    QCOMPARE(s["counts"]["notes"].asInt(), notes);
    QVERIFY2(notes >= 5000, std::to_string(notes).c_str());  // SC-003 fixture size
    QCOMPARE(s["counts"]["sections"].asInt(), static_cast<std::int64_t>(c.sections.size()));
    QCOMPARE(s["counts"]["chords"].asInt(), static_cast<std::int64_t>(c.chords.size()));
    QCOMPARE(s["counts"]["motifs"].asInt(), static_cast<std::int64_t>(c.motifs.size()));
    QCOMPARE(s["tracks"].size(), c.tracks.size());
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Json& t = s["tracks"].asArray()[i];
        const Track& e = c.tracks[i];
        QCOMPARE(t["name"].asString(), e.name);
        QCOMPARE(t["role"].asString(), roleName(e.role));
        QCOMPARE(t["channel"].asInt(), static_cast<std::int64_t>(e.channel + 1));
        QCOMPARE(t["program"].asInt(), static_cast<std::int64_t>(e.program));
        QCOMPARE(t["engine"].asString(), e.engine);
        QCOMPARE(t["notes"].asInt(), static_cast<std::int64_t>(e.notes.size()));
        int lo = 128, hi = -1;
        for (const auto& n : e.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        QCOMPARE(t["low"].asInt(), static_cast<std::int64_t>(e.notes.empty() ? -1 : lo));
        QCOMPARE(t["high"].asInt(), static_cast<std::int64_t>(hi));
        QCOMPARE(t["locked"].asBool(), e.locked);
        QCOMPARE(t["muted"].asBool(), e.muted);
    }
}

void TestMcpInspection::sectionsHarmonyMotifsMatch() {
    const std::string text = bigPlan();
    mgtest::McpWorkspaceFixture f({{"ref.mgl", text}});
    const auto o = f.open("ref.mgl");
    const Composition c = oracle(text);
    auto sec = f.call("score.sections", with(target(o), {{"limit", Json(200)}}));
    QVERIFY2(!sec.isError, sec.text.c_str());
    QCOMPARE(sec.structured["total"].asInt(), static_cast<std::int64_t>(c.sections.size()));
    QCOMPARE(sec.structured["next_offset"].asInt(), std::int64_t{-1});
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const Json& s = sec.structured["items"].asArray()[i];
        QCOMPARE(s["index"].asInt(), static_cast<std::int64_t>(i));
        QCOMPARE(s["label"].asString(), c.sections[i].label);
        QCOMPARE(s["type"].asString(), c.sections[i].type);
        QCOMPARE(s["start_bar"].asInt(), static_cast<std::int64_t>(c.sections[i].startBar + 1));
        QCOMPARE(s["bars"].asInt(), static_cast<std::int64_t>(c.sections[i].bars));
        QCOMPARE(s["locked"].asBool(), c.sections[i].locked);
    }
    // chords: page through with limit 7
    std::vector<Json> chords;
    std::int64_t off = 0;
    while (off >= 0) {
        auto h = f.call("score.harmony", with(target(o), {{"offset", Json(off)}, {"limit", Json(7)}}));
        QVERIFY2(!h.isError, h.text.c_str());
        for (const auto& it : h.structured["items"].asArray()) chords.push_back(it);
        off = h.structured["next_offset"].asInt();
    }
    QCOMPARE(chords.size(), c.chords.size());
    for (std::size_t i = 0; i < c.chords.size(); ++i) {
        QCOMPARE(chords[i]["start"].asInt(), static_cast<std::int64_t>(c.chords[i].start));
        QCOMPARE(chords[i]["duration"].asInt(), static_cast<std::int64_t>(c.chords[i].duration));
        QCOMPARE(chords[i]["symbol"].asString(), c.chords[i].symbol);
        QCOMPARE(chords[i]["root"].asInt(), static_cast<std::int64_t>(c.chords[i].root));
        QCOMPARE(chords[i]["pitch_classes"].size(), c.chords[i].pitchClasses.size());
        QCOMPARE(chords[i]["locked"].asBool(), c.chords[i].locked);
        QCOMPARE(chords[i]["bar"].asInt(), static_cast<std::int64_t>(c.timeMap.tickToBar(c.chords[i].start).bar + 1));
    }
    // chord bar filter: bars 5..8 contain exactly the chords starting there
    auto hb = f.call("score.harmony", with(target(o), {{"from_bar", Json(5)}, {"to_bar", Json(8)}, {"limit", Json(200)}}));
    QVERIFY2(!hb.isError, hb.text.c_str());
    std::int64_t expect = 0;
    for (const auto& ch : c.chords)
        if (ch.start >= c.timeMap.barToTick(4) && ch.start < c.timeMap.barToTick(8)) ++expect;
    QCOMPARE(hb.structured["total"].asInt(), expect);
    auto m = f.call("score.motifs", with(target(o), {{"limit", Json(200)}}));
    QVERIFY2(!m.isError, m.text.c_str());
    QCOMPARE(m.structured["total"].asInt(), static_cast<std::int64_t>(c.motifs.size()));
    for (std::size_t i = 0; i < c.motifs.size(); ++i) {
        QCOMPARE(m.structured["items"].asArray()[i]["id"].asString(), c.motifs[i].id);
        QCOMPARE(m.structured["items"].asArray()[i]["degrees"].size(), c.motifs[i].degrees.size());
    }
    QCOMPARE(m.structured["themes"].size(), std::size_t{1});
    const Json& th = m.structured["themes"].asArray()[0];
    QCOMPARE(th["name"].asString(), std::string("MAIN"));
    QCOMPARE(th["motif"].size(), std::size_t{4});
    QCOMPARE(th["motif"].asArray()[0].asString(), std::string("D5"));
    QCOMPARE(th["rhythm"].asArray()[3].asString(), std::string("1/2"));
    QCOMPARE(m.structured["themes_truncated"].asBool(true), false);
}

void TestMcpInspection::notesPagingConcatenates() {
    const std::string text = bigPlan();
    mgtest::McpWorkspaceFixture f({{"ref.mgl", text}});
    const auto o = f.open("ref.mgl");
    const Composition c = oracle(text);
    for (const char* trackName : {"ARP", "BASS"}) {
        const Track* t = trackNamed(c, trackName);
        QVERIFY(t != nullptr);
        std::vector<Note> expected = t->notes;
        std::stable_sort(expected.begin(), expected.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
        for (int limit : {7, 500}) {
            std::vector<Json> got;
            std::int64_t off = 0;
            int pages = 0;
            while (off >= 0) {
                auto r = f.call("score.notes", with(target(o), {{"track", Json(trackName)}, {"offset", Json(off)}, {"limit", Json(limit)}}));
                QVERIFY2(!r.isError, r.text.c_str());
                QVERIFY(r.structured["items"].size() <= static_cast<std::size_t>(limit));
                QCOMPARE(r.structured["total"].asInt(), static_cast<std::int64_t>(expected.size()));
                QCOMPARE(r.structured["offset"].asInt(), off);
                for (const auto& it : r.structured["items"].asArray()) got.push_back(it);
                const std::int64_t next = r.structured["next_offset"].asInt();
                QVERIFY(next == -1 || next == off + static_cast<std::int64_t>(r.structured["items"].size()));
                off = next;
                ++pages;
            }
            QCOMPARE(got.size(), expected.size());
            std::set<std::int64_t> ids;
            for (std::size_t i = 0; i < expected.size(); ++i) {
                const Note& e = expected[i];
                QCOMPARE(got[i]["id"].asInt(), static_cast<std::int64_t>(e.id));
                QCOMPARE(got[i]["start"].asInt(), static_cast<std::int64_t>(e.start));
                QCOMPARE(got[i]["duration"].asInt(), static_cast<std::int64_t>(e.duration));
                QCOMPARE(got[i]["end"].asInt(), static_cast<std::int64_t>(e.end()));
                QCOMPARE(got[i]["pitch"].asInt(), static_cast<std::int64_t>(e.pitch));
                QCOMPARE(got[i]["velocity"].asInt(), static_cast<std::int64_t>(e.velocity));
                QCOMPARE(got[i]["locked"].asBool(), e.locked);
                const auto bp = c.timeMap.tickToBar(e.start);
                QCOMPARE(got[i]["bar"].asInt(), static_cast<std::int64_t>(bp.bar + 1));
                QCOMPARE(got[i]["tick_in_bar"].asInt(), static_cast<std::int64_t>(bp.tickInBar));
                ids.insert(got[i]["id"].asInt());
            }
            QCOMPARE(ids.size(), expected.size());  // no duplicates
            QVERIFY(pages >= 2);
        }
    }
    // bar range: exactly the notes starting in bars 3..4 (1-based inclusive), with limit 1 paging
    const Track* bass = trackNamed(c, "BASS");
    std::int64_t expect = 0;
    for (const auto& n : bass->notes)
        if (n.start >= c.timeMap.barToTick(2) && n.start < c.timeMap.barToTick(4)) ++expect;
    QVERIFY(expect > 0);
    std::int64_t off = 0, seen = 0;
    while (off >= 0) {
        auto r = f.call("score.notes", with(target(o), {{"track", Json("BASS")}, {"from_bar", Json(3)}, {"to_bar", Json(4)}, {"offset", Json(off)}, {"limit", Json(1)}}));
        QVERIFY2(!r.isError, r.text.c_str());
        for (const auto& it : r.structured["items"].asArray()) {
            QVERIFY(it["bar"].asInt() >= 3 && it["bar"].asInt() <= 4);
            ++seen;
        }
        off = r.structured["next_offset"].asInt();
    }
    QCOMPARE(seen, expect);
    // offset beyond the total: empty page, no next page
    auto beyond = f.call("score.notes", with(target(o), {{"track", Json("BASS")}, {"offset", Json(9999999)}}));
    QVERIFY(!beyond.isError);
    QCOMPARE(beyond.structured["items"].size(), std::size_t{0});
    QCOMPARE(beyond.structured["next_offset"].asInt(), std::int64_t{-1});
}

void TestMcpInspection::candidateView() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    const std::string tx = R"({"mgl_patch":1,"base_revision":")" + o.revision + R"(","ops":[{"op":"adjust_track","track":"BASS","transpose":2}]})";
    auto cand = f.call("candidate.create", with(target(o), {{"transaction", Json(tx)}}));
    QVERIFY2(!cand.isError, cand.text.c_str());
    const std::string cid = cand.structured["candidate_id"].asString();
    auto base = f.call("score.notes", with(target(o), {{"track", Json("BASS")}, {"limit", Json(500)}}));
    auto cv = f.call("score.notes", with(target(o), {{"track", Json("BASS")}, {"limit", Json(500)}, {"candidate_id", Json(cid)}}));
    QVERIFY(!base.isError && !cv.isError);
    QCOMPARE(base.structured["total"].asInt(), cv.structured["total"].asInt());
    QVERIFY(base.structured["total"].asInt() > 0);
    for (std::size_t i = 0; i < base.structured["items"].size(); ++i)
        QCOMPARE(cv.structured["items"].asArray()[i]["pitch"].asInt(), base.structured["items"].asArray()[i]["pitch"].asInt() + 2);
    auto cs = f.call("score.summary", with(target(o), {{"candidate_id", Json(cid)}}));
    QVERIFY(!cs.isError);
    QCOMPARE(cs.structured["candidate"].asBool(), true);
    QCOMPARE(cs.structured["revision"].asString(), cand.structured["revision"].asString());
}

void TestMcpInspection::schemaValidationRefusals() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    const Json t = target(o);
    struct Case { const char* tool; Json a; const char* pointer; };
    const std::vector<Case> cases = {
        {"score.summary", with(t, {{"extra", Json(1)}}), ""},
        {"score.summary", args({{"session_id", Json(o.session)}}), ""},
        {"score.summary", args({{"session_id", Json("C:\\Users\\x")}, {"project_id", Json(o.project)}}), "/session_id"},
        {"score.notes", with(t, {{"track", Json("BASS")}, {"limit", Json(501)}}), "/limit"},
        {"score.notes", with(t, {{"track", Json("BASS")}, {"limit", Json(0)}}), "/limit"},
        {"score.notes", with(t, {{"track", Json("BASS")}, {"offset", Json(-1)}}), "/offset"},
        {"score.notes", with(t, {{"track", Json(7)}}), "/track"},
        {"score.notes", with(t, {{"track", Json(std::string(65, 'x'))}}), "/track"},
        {"score.notes", with(t, {{"track", Json("BASS")}, {"from_bar", Json(0)}}), "/from_bar"},
        {"score.sections", with(t, {{"limit", Json(201)}}), "/limit"},
        {"score.harmony", with(t, {{"offset", Json("0")}}), "/offset"},
        {"score.motifs", with(t, {{"candidate_id", Json("c_123")}}), "/candidate_id"},
        {"engines.search", args({{"query", Json(std::string(65, 'q'))}}), "/query"},
        {"engines.search", args({{"role", Json("kazoo")}}), "/role"},
        {"engines.search", args({{"limit", Json(1000)}}), "/limit"},
        {"metrics.catalog", args({{"kind", Json("taste")}}), "/kind"},
        {"metrics.catalog", args({{"family", Json(3)}}), "/family"},
    };
    QVERIFY(cases.size() >= 12);
    for (const auto& c : cases) {
        auto r = f.call(c.tool, c.a);
        QVERIFY2(r.isError, (std::string(c.tool) + " " + c.a.dump()).c_str());
        QVERIFY2(r.text.find("invalid arguments") != std::string::npos, r.text.c_str());
        bool found = false;
        for (const auto& e : r.structured["errors"].asArray())
            if (e["path"].asString() == c.pointer || std::string(c.pointer).empty()) found = true;
        QVERIFY2(found, (std::string(c.tool) + ": " + r.structured.dump()).c_str());
    }
}

void TestMcpInspection::boundedContext() {
    const std::string text = bigPlan();
    mgtest::McpWorkspaceFixture f({{"ref.mgl", text}});
    const auto o = f.open("ref.mgl");
    const Json t = target(o);
    std::vector<mgtest::ToolCall> calls;
    calls.push_back(f.call("score.summary", t));
    calls.push_back(f.call("score.sections", with(t, {{"limit", Json(200)}})));
    calls.push_back(f.call("score.notes", with(t, {{"track", Json("ARP")}, {"limit", Json(500)}})));
    calls.push_back(f.call("score.notes", with(t, {{"track", Json("DRUMS")}, {"limit", Json(500)}})));
    calls.push_back(f.call("score.harmony", with(t, {{"limit", Json(200)}})));
    calls.push_back(f.call("score.motifs", with(t, {{"limit", Json(200)}})));
    calls.push_back(f.call("engines.search", args({{"limit", Json(200)}})));
    calls.push_back(f.call("metrics.catalog", args({{"limit", Json(200)}})));
    QCOMPARE(calls[2].structured["items"].size(), std::size_t{500});  // a full maximal notes page
    for (const auto& c : calls) {
        QVERIFY2(!c.isError, c.text.c_str());
        QVERIFY2(c.bytes <= mcp::kMaxToolResultBytes, std::to_string(c.bytes).c_str());
    }
    for (const auto& e : calls[6].structured["items"].asArray()) QVERIFY(e["description"].asString().size() <= mcp::kMaxToolTextBytes);
    for (const auto& e : calls[7].structured["items"].asArray()) QVERIFY(e["direction"].asString().size() <= mcp::kMaxToolTextBytes);
}

void TestMcpInspection::readOnlyInvariance() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    const std::string tx = R"({"mgl_patch":1,"base_revision":")" + o.revision + R"(","ops":[{"op":"adjust_track","track":"BASS","mute":true}]})";
    auto cand = f.call("candidate.create", with(target(o), {{"transaction", Json(tx)}}));
    QVERIFY(!cand.isError);
    const std::string cid = cand.structured["candidate_id"].asString();
    auto* s = f.ws()->session(o.session);
    const std::string projRev = s->open.at(o.project).revision;
    const std::string candRev = s->candidates.at(cid).revision;
    const auto openCount = s->open.size(), candCount = s->candidates.size();
    for (const char* tool : {"score.summary", "score.sections", "score.harmony", "score.motifs"}) {
        f.call(tool, target(o));
        f.call(tool, with(target(o), {{"candidate_id", Json(cid)}}));
    }
    f.call("score.notes", with(target(o), {{"track", Json("BASS")}}));
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), projRev);
    QCOMPARE(mgl::revisionOf(s->candidates.at(cid).project), candRev);
    QCOMPARE(s->open.size(), openCount);
    QCOMPARE(s->candidates.size(), candCount);
}

void TestMcpInspection::typedErrors() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}, {"b.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    // project listed but not opened
    std::string other;
    const auto listed = f.call("workspace.list_projects", args({{"session_id", Json(o.session)}}));
    for (const auto& p : listed.structured["projects"].asArray())
        if (p["name"].asString() == "b.mgl") other = p["project_id"].asString();
    QVERIFY2(!other.empty(), listed.text.c_str());
    auto notOpen = f.call("score.summary", args({{"session_id", Json(o.session)}, {"project_id", Json(other)}}));
    QVERIFY(notOpen.isError);
    QVERIFY2(notOpen.text.find("mcp.inspect.not_open") != std::string::npos, notOpen.text.c_str());
    QCOMPARE(f.ws()->session(o.session)->open.size(), std::size_t{1});  // no implicit open
    // candidate of another project
    f.call("workspace.open_project", args({{"session_id", Json(o.session)}, {"project_id", Json(other)}}));
    const std::string rev = f.ws()->session(o.session)->open.at(other).revision;
    const std::string tx = R"({"mgl_patch":1,"base_revision":")" + rev + R"(","ops":[{"op":"adjust_track","track":"BASS","mute":true}]})";
    const std::string cid = f.call("candidate.create", args({{"session_id", Json(o.session)}, {"project_id", Json(other)}, {"transaction", Json(tx)}})).structured["candidate_id"].asString();
    auto mismatch = f.call("score.summary", with(target(o), {{"candidate_id", Json(cid)}}));
    QVERIFY(mismatch.isError);
    QVERIFY2(mismatch.text.find("mcp.inspect.candidate_mismatch") != std::string::npos, mismatch.text.c_str());
    auto unknownCand = f.call("score.summary", with(target(o), {{"candidate_id", Json("c_" + std::string(32, 'a'))}}));
    QVERIFY(unknownCand.isError && unknownCand.text.find("mcp.workspace.unknown_candidate") != std::string::npos);
    auto unknownTrack = f.call("score.notes", with(target(o), {{"track", Json("NOPE")}}));
    QVERIFY(unknownTrack.isError && unknownTrack.text.find("mcp.inspect.unknown_track") != std::string::npos);
    auto badRange = f.call("score.notes", with(target(o), {{"track", Json("BASS")}, {"from_bar", Json(4)}, {"to_bar", Json(2)}}));
    QVERIFY(badRange.isError && badRange.text.find("mcp.inspect.bar_range") != std::string::npos);
    auto unknownProject = f.call("score.summary", args({{"session_id", Json(o.session)}, {"project_id", Json("p_" + std::string(32, 'b'))}}));
    QVERIFY(unknownProject.isError && unknownProject.text.find("mcp.workspace.unknown_project") != std::string::npos);
    f.call("workspace.close_session", args({{"session_id", Json(o.session)}}));
    auto closed = f.call("score.summary", target(o));
    QVERIFY(closed.isError && closed.text.find("mcp.workspace.unknown_session") != std::string::npos);
    // no error ever names the temporary directory
    for (const auto* r : {&notOpen, &mismatch, &unknownCand, &unknownTrack, &badRange, &unknownProject, &closed}) {
        const std::string all = r->text + r->structured.dump();
        const auto u8 = f.base().generic_u8string();
        QVERIFY(all.find(std::string(u8.begin(), u8.end())) == std::string::npos);
        QVERIFY(all.find(":\\") == std::string::npos);
    }
    // no workspace configured at all
    mcp::ToolContext ctx;
    auto none = f.registry().call("score.summary", target(o), ctx);
    QVERIFY(none && none->isError);
}

void TestMcpInspection::engineSearchMatchesRegistry() {
    mgtest::McpWorkspaceFixture f({});
    const auto list = gen::GeneratorRegistry::builtin().list();
    auto all = f.call("engines.search", args({{"limit", Json(200)}}));
    QVERIFY2(!all.isError, all.text.c_str());
    QCOMPARE(all.structured["total"].asInt(), static_cast<std::int64_t>(list.size()));
    // page through everything: registry order, every strategy reachable
    std::vector<std::string> ids;
    std::int64_t off = 0;
    while (off >= 0) {
        auto r = f.call("engines.search", args({{"offset", Json(off)}, {"limit", Json(200)}}));
        for (const auto& e : r.structured["items"].asArray()) ids.push_back(e["id"].asString());
        off = r.structured["next_offset"].asInt();
    }
    QCOMPARE(ids.size(), list.size());
    for (std::size_t i = 0; i < list.size(); ++i) QCOMPARE(ids[i], list[i].id);
    // query: case-insensitive over id, name, category, description
    auto q = f.call("engines.search", args({{"query", Json("ARP_UP")}, {"limit", Json(200)}}));
    std::int64_t expect = 0;
    for (const auto& s : list) {
        const std::string hay = lower(s.id + "\n" + s.name + "\n" + s.category + "\n" + s.description);
        if (hay.find("arp_up") != std::string::npos) ++expect;
    }
    QCOMPARE(q.structured["total"].asInt(), expect);
    QVERIFY(expect >= 1);
    QCOMPARE(q.structured["items"].asArray()[0]["id"].asString(), std::string("arp_up"));
    // category and role filters
    auto cat = f.call("engines.search", args({{"category", Json("bass")}, {"limit", Json(200)}}));
    auto role = f.call("engines.search", args({{"role", Json("drums")}, {"limit", Json(200)}}));
    std::int64_t nCat = 0, nRole = 0;
    for (const auto& s : list) {
        if (s.category == "bass") ++nCat;
        if (std::find(s.roles.begin(), s.roles.end(), TrackRole::Drums) != s.roles.end()) ++nRole;
    }
    QCOMPARE(cat.structured["total"].asInt(), nCat);
    QCOMPARE(role.structured["total"].asInt(), nRole);
    for (const auto& e : cat.structured["items"].asArray()) QCOMPARE(e["category"].asString(), std::string("bass"));
    auto none = f.call("engines.search", args({{"query", Json("zz_no_such_engine_zz")}}));
    QCOMPARE(none.structured["total"].asInt(), std::int64_t{0});
    QCOMPARE(none.structured["next_offset"].asInt(), std::int64_t{-1});
}

void TestMcpInspection::metricCatalogMatchesRegistry() {
    mgtest::McpWorkspaceFixture f({});
    const auto& reg = analysis::metricRegistry();
    std::vector<Json> got;
    std::int64_t off = 0;
    std::string schema;
    while (off >= 0) {
        auto r = f.call("metrics.catalog", args({{"offset", Json(off)}, {"limit", Json(37)}}));
        QVERIFY2(!r.isError, r.text.c_str());
        schema = r.structured["schema_version"].asString();
        for (const auto& e : r.structured["items"].asArray()) got.push_back(e);
        off = r.structured["next_offset"].asInt();
    }
    QCOMPARE(schema, std::string(analysis::kMetricSchemaVersion));
    QCOMPARE(got.size(), reg.size());
    QVERIFY(got.size() >= 100);
    for (std::size_t i = 0; i < reg.size(); ++i) {
        QCOMPARE(got[i]["id"].asString(), reg[i].id);
        QCOMPARE(got[i]["family"].asString(), reg[i].family);
        QCOMPARE(got[i]["kind"].asString(), analysis::kindName(reg[i].kind));
        QCOMPARE(got[i]["baseline"].asBool(), reg[i].baseline);
        QCOMPARE(got[i]["target_low"].asDouble(), reg[i].targetLow);
    }
    auto fam = f.call("metrics.catalog", args({{"family", Json(reg.back().family)}, {"limit", Json(200)}}));
    std::int64_t n = 0;
    for (const auto& s : reg) n += s.family == reg.back().family ? 1 : 0;
    QCOMPARE(fam.structured["total"].asInt(), n);
    auto conf = f.call("metrics.catalog", args({{"kind", Json("conformance")}, {"limit", Json(200)}}));
    std::int64_t nc = 0;
    for (const auto& s : reg) nc += s.kind == analysis::MetricKind::Conformance ? 1 : 0;
    QCOMPARE(conf.structured["total"].asInt(), nc);
    // MG-623: the guard kind filters to exactly the guard metrics (the song family's fit and energy guards).
    auto guard = f.call("metrics.catalog", args({{"kind", Json("guard")}, {"limit", Json(200)}}));
    QVERIFY2(!guard.isError, guard.text.c_str());
    std::int64_t ng = 0;
    for (const auto& s : reg) ng += s.kind == analysis::MetricKind::Guard ? 1 : 0;
    QCOMPARE(ng, std::int64_t(5));
    QCOMPARE(guard.structured["total"].asInt(), ng);
    for (const auto& e : guard.structured["items"].asArray()) QCOMPARE(e["kind"].asString(), std::string("guard"));
}

MG_QTEST_MAIN(test_mcp_inspection, TestMcpInspection)
#include "test_mcp_inspection.moc"
