// MG-191 arrangement tools. Acceptance: seven-role test and change scope. A seven-part fixture plan (drums, bass, piano, lead,
// pad, strings, arpeggio) is opened in a workspace; every reported figure (roles, registers against the orchestration lanes,
// out-of-lane counts, per-section density, orchestration preview) is recomputed here from the stored compiled score, and
// arrangement.apply is checked to change exactly the declared parts (the other parts, sections, chords and meters identical).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

const char* kSevenRoles = R"(MGL 1
COMPOSITION "Seven role study"
TEMPO 110
KEY D_MINOR
METER 4/4
SECTION A 4 BARS { TYPE verse; ENERGY 0.4 }
SECTION B 4 BARS { TYPE chorus; ENERGY 0.8 }
HARMONY main { i | VI | III | VII }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK PIANO { ROLE piano; ENGINE comp_block }
TRACK LEAD { ROLE lead; ENGINE contour_arch; SECTIONS B }
TRACK PAD { ROLE pad; ENGINE pad_voice_led }
TRACK STRINGS { ROLE strings; ENGINE comp_broken; SECTIONS A }
TRACK ARP { ROLE arpeggio; ENGINE arp_up; SECTIONS B }
)";

Json target(const mgtest::McpWorkspaceFixture::Opened& o) {
    return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
}

const gen::Lane* laneOf(TrackRole r, const std::vector<gen::Lane>& lanes) {
    if (r == TrackRole::Drums || r == TrackRole::Percussion) return nullptr;
    for (const auto& l : lanes)
        if (l.role == r) return &l;
    return nullptr;
}

}  // namespace

class TestMcpArrangement : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void sevenRoles();
    void densityPerSection();
    void orchestrationPreview();
    void templatesAndSections();
    void transitions();
    void applyChangesOnlyDeclaredParts();
    void applyRefusals();
};

void TestMcpArrangement::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    for (const char* n : {"arrangement.roles", "arrangement.density", "arrangement.orchestrate"}) {
        const auto* t = reg.find(n);
        QVERIFY2(t, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QVERIFY(t->capabilities == std::vector<std::string>{"score.read"});
    }
    for (const char* n : {"arrangement.templates", "arrangement.sections", "arrangement.transition"}) {
        const auto* t = reg.find(n);
        QVERIFY2(t, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QVERIFY(t->capabilities == std::vector<std::string>{"catalog.read"});
    }
    const auto* a = reg.find("arrangement.apply");
    QVERIFY(a);
    QCOMPARE(a->sideEffect, mcp::SideEffect::CandidateWrite);
    QVERIFY((a->capabilities == std::vector<std::string>{"candidate.write", "score.read"}));
}

void TestMcpArrangement::sevenRoles() {
    mgtest::McpWorkspaceFixture f({{"seven.mgl", kSevenRoles}});
    const auto o = f.open("seven.mgl");
    auto r = f.call("arrangement.roles", target(o));
    QVERIFY2(!r.isError, r.text.c_str());
    QCOMPARE(r.structured["role_count"].asInt(), std::int64_t{7});
    std::set<std::string> roles;
    for (const auto& x : r.structured["roles"].asArray()) roles.insert(x.asString());
    QVERIFY((roles == std::set<std::string>{"drums", "bass", "piano", "lead", "pad", "strings", "arpeggio"}));
    // independent oracle on the stored compiled score
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    const auto lanes = gen::defaultLanes();
    const auto& parts = r.structured["parts"].asArray();
    QCOMPARE(parts.size(), score.tracks.size());
    for (std::size_t i = 0; i < score.tracks.size(); ++i) {
        const Track& t = score.tracks[i];
        const Json& p = parts[i];
        QCOMPARE(p["name"].asString(), t.name);
        QCOMPARE(p["role"].asString(), roleName(t.role));
        QCOMPARE(p["notes"].asInt(), static_cast<std::int64_t>(t.notes.size()));
        QVERIFY2(!t.notes.empty(), t.name.c_str());
        int lo = 127, hi = 0;
        for (const auto& n : t.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        QCOMPARE(p["low"].asInt(), std::int64_t{lo});
        QCOMPARE(p["high"].asInt(), std::int64_t{hi});
        const gen::Lane* l = laneOf(t.role, lanes);
        if (!l) {
            QVERIFY(p["lane"].isNull());
            QCOMPARE(p["out_of_lane"].asInt(), std::int64_t{0});
            continue;
        }
        QCOMPARE(p["lane"]["low"].asInt(), std::int64_t{l->low});
        QCOMPARE(p["lane"]["high"].asInt(), std::int64_t{l->high});
        std::int64_t out = 0;
        for (const auto& n : t.notes) out += (n.pitch < l->low || n.pitch > l->high) ? 1 : 0;
        QCOMPARE(p["out_of_lane"].asInt(), out);
    }
}

void TestMcpArrangement::densityPerSection() {
    mgtest::McpWorkspaceFixture f({{"seven.mgl", kSevenRoles}});
    const auto o = f.open("seven.mgl");
    auto r = f.call("arrangement.density", target(o));
    QVERIFY2(!r.isError, r.text.c_str());
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    const auto& secs = r.structured["items"].asArray();
    QCOMPARE(secs.size(), score.sections.size());
    for (std::size_t s = 0; s < score.sections.size(); ++s) {
        const Section& sec = score.sections[s];
        const Tick t0 = score.timeMap.barToTick(sec.startBar), t1 = score.timeMap.barToTick(sec.startBar + sec.bars);
        std::int64_t beats = 0;
        for (int b = sec.startBar; b < sec.startBar + sec.bars; ++b) beats += score.timeMap.meterAtBar(b).numerator;
        QCOMPARE(secs[s]["label"].asString(), sec.label);
        QCOMPARE(secs[s]["start_bar"].asInt(), std::int64_t{sec.startBar + 1});
        QCOMPARE(secs[s]["beats"].asInt(), beats);
        std::set<std::string> active;
        const auto& parts = secs[s]["parts"].asArray();
        QCOMPARE(parts.size(), score.tracks.size());
        for (std::size_t i = 0; i < score.tracks.size(); ++i) {
            std::int64_t on = 0;
            for (const auto& n : score.tracks[i].notes) on += (n.start >= t0 && n.start < t1) ? 1 : 0;
            QCOMPARE(parts[i]["notes"].asInt(), on);
            QVERIFY(std::abs(parts[i]["notes_per_beat"].asDouble() - double(on) / double(beats)) < 1e-9);
            if (on > 0) active.insert(roleName(score.tracks[i].role));
        }
        std::set<std::string> reported;
        for (const auto& x : secs[s]["active_roles"].asArray()) reported.insert(x.asString());
        QVERIFY(reported == active);
    }
    // lead and arpeggio play only in B, strings only in A: five roles active in A, six in B
    QCOMPARE(secs[0]["active_roles"].size(), std::size_t{5});
    QCOMPARE(secs[1]["active_roles"].size(), std::size_t{6});
    // paging
    Json p1 = target(o);
    p1["limit"] = Json(1);
    auto first = f.call("arrangement.density", p1);
    QCOMPARE(first.structured["items"].size(), std::size_t{1});
    QCOMPARE(first.structured["next_offset"].asInt(), std::int64_t{1});
    p1["offset"] = Json(1);
    auto second = f.call("arrangement.density", p1);
    QCOMPARE(second.structured["items"].asArray()[0]["label"].asString(), score.sections[1].label);
    QCOMPARE(second.structured["next_offset"].asInt(), std::int64_t{-1});
}

void TestMcpArrangement::orchestrationPreview() {
    mgtest::McpWorkspaceFixture f({{"seven.mgl", kSevenRoles}});
    const auto o = f.open("seven.mgl");
    auto* s = f.ws()->session(o.session);
    // lock the PAD part (as the studio does) so the preview must skip it
    auto& proj = s->open.at(o.project);
    for (auto& t : proj.project.score.tracks)
        if (t.name == "PAD") t.locked = true;
    proj.revision = mgl::revisionOf(proj.project);
    const std::string rev = proj.revision;
    const Composition before = proj.project.score;
    auto r = f.call("arrangement.orchestrate", target(o));
    QVERIFY2(!r.isError, r.text.c_str());
    QCOMPARE(r.structured["revision"].asString(), rev);
    QCOMPARE(mgl::revisionOf(proj.project), rev);  // nothing changed
    QVERIFY(proj.project.score.tracks == before.tracks);
    QCOMPARE(r.structured["skipped_locked"].size(), std::size_t{1});
    QCOMPARE(r.structured["skipped_locked"].asArray()[0].asString(), std::string("PAD"));
    // oracle: the library pass on a copy of the unlocked parts
    std::vector<Track> copy;
    for (const auto& t : before.tracks)
        if (!t.locked) copy.push_back(t);
    const int changes = gen::orchestrate(copy, gen::defaultLanes(), before.timeMap);
    QCOMPARE(r.structured["changes"].asInt(), std::int64_t{changes});
    QCOMPARE(r.structured["clashes_before"].asInt(), std::int64_t{gen::findClashes(before.tracks).clashes});
    std::map<std::string, const Track*> after;
    for (const auto& t : copy) after[t.name] = &t;
    for (const auto& p : r.structured["parts"].asArray()) {
        const std::string name = p["name"].asString();
        QVERIFY2(name != "PAD", "locked part reported as changed");
        const Track* a = after.at(name);
        const Track* b = nullptr;
        for (const auto& t : before.tracks)
            if (t.name == name) b = &t;
        QCOMPARE(p["notes_thinned"].asInt(), static_cast<std::int64_t>(b->notes.size() - a->notes.size()));
        std::map<StableId, int> pitch;
        for (const auto& n : b->notes) pitch[n.id] = n.pitch;
        std::int64_t moved = 0;
        for (const auto& n : a->notes) moved += pitch.count(n.id) && pitch[n.id] != n.pitch ? 1 : 0;
        QCOMPARE(p["pitches_moved"].asInt(), moved);
    }
    // on a candidate whose LEAD part sits two octaves below its lane, the preview moves pitches (and the candidate is unchanged)
    Json ap = target(o);
    ap["base_revision"] = Json(rev);
    ap["changes"] = Json(JsonArray{args({{"track", Json("LEAD")}, {"transpose", Json(-24)}})});
    auto cand = f.call("arrangement.apply", ap);
    QVERIFY2(!cand.isError, cand.text.c_str());
    const std::string cid = cand.structured["candidate_id"].asString();
    Json ct = target(o);
    ct["candidate_id"] = Json(cid);
    auto pc = f.call("arrangement.orchestrate", ct);
    QVERIFY2(!pc.isError, pc.text.c_str());
    QCOMPARE(pc.structured["revision"].asString(), s->candidates.at(cid).revision);
    QCOMPARE(mgl::revisionOf(s->candidates.at(cid).project), s->candidates.at(cid).revision);
    std::int64_t leadMoved = -1;
    for (const auto& p : pc.structured["parts"].asArray())
        if (p["name"].asString() == "LEAD") leadMoved = p["pitches_moved"].asInt();
    QVERIFY2(leadMoved > 0, pc.text.c_str());
    std::vector<Track> ccopy;
    for (const auto& t : s->candidates.at(cid).project.score.tracks)
        if (!t.locked) ccopy.push_back(t);
    QCOMPARE(pc.structured["changes"].asInt(), std::int64_t{gen::orchestrate(ccopy, gen::defaultLanes(), before.timeMap)});
}

void TestMcpArrangement::templatesAndSections() {
    mgtest::McpWorkspaceFixture f({});
    auto page = f.call("arrangement.templates", args({{"limit", Json(5)}}));
    QVERIFY2(!page.isError, page.text.c_str());
    QCOMPARE(page.structured["total"].asInt(), static_cast<std::int64_t>(gen::arrangementTemplates().size()));
    QCOMPARE(page.structured["items"].size(), std::size_t{5});
    for (const auto& t : gen::arrangementTemplates()) {
        auto r = f.call("arrangement.sections", args({{"template", Json(t.id)}}));
        QVERIFY2(!r.isError, (t.id + " " + r.text).c_str());
        int bar = 1, total = 0;
        const auto& secs = r.structured["sections"].asArray();
        QCOMPARE(secs.size(), t.sections.size());
        for (std::size_t i = 0; i < secs.size(); ++i) {
            QCOMPARE(secs[i]["start_bar"].asInt(), std::int64_t{bar});
            QCOMPARE(secs[i]["end_bar"].asInt(), std::int64_t{bar + t.sections[i].bars - 1});
            QCOMPARE(secs[i]["label"].asString(), t.sections[i].label);
            bar += t.sections[i].bars;
            total += t.sections[i].bars;
        }
        QCOMPARE(r.structured["total_bars"].asInt(), std::int64_t{total});
    }
    auto custom = f.call("arrangement.sections", args({{"spec", Json("intro:4:0.2:DB,verse:8:0.5:DBKL,chorus:8:0.9:DBKLP")}, {"tempo", Json(100)}}));
    QVERIFY2(!custom.isError, custom.text.c_str());
    QCOMPARE(custom.structured["total_bars"].asInt(), std::int64_t{20});
    QCOMPARE(custom.structured["sections"].asArray()[2]["start_bar"].asInt(), std::int64_t{13});
    QVERIFY(std::abs(custom.structured["minutes"].asDouble() - 20.0 * 4 / 100.0) < 1e-9);
    auto bad = f.call("arrangement.sections", args({{"spec", Json("intro:zero")}}));
    QVERIFY(bad.isError && bad.text.find("gen.bad_template") != std::string::npos);
    auto unknown = f.call("arrangement.sections", args({{"template", Json("no_such_form")}}));
    QVERIFY(unknown.isError && unknown.text.find("gen.unknown_form") != std::string::npos);
    auto both = f.call("arrangement.sections", args({{"template", Json("pop")}, {"spec", Json("a:4:0.5:D")}}));
    QVERIFY(both.isError && both.text.find("mcp.arrangement.source") != std::string::npos);
    auto neither = f.call("arrangement.sections", Json::object());
    QVERIFY(neither.isError && neither.text.find("mcp.arrangement.source") != std::string::npos);
}

void TestMcpArrangement::transitions() {
    mgtest::McpWorkspaceFixture f({});
    for (const char* kind : {"fill", "pickup", "riser", "bridge"}) {
        for (int w : {2, 4}) {
            auto r = f.call("arrangement.transition", args({{"kind", Json(kind)}, {"start_bar", Json(1)}, {"bars", Json(8)}, {"boundary_bar", Json(9)},
                                                            {"window_beats", Json(w)}, {"next_key", args({{"tonic", Json("G")}, {"scale", Json("major")}})}}));
            QVERIFY2(!r.isError, r.text.c_str());
            const std::int64_t w1 = 8 * 1920, w0 = w1 - w * 480;
            QCOMPARE(r.structured["window"]["start_tick"].asInt(), w0);
            QCOMPARE(r.structured["window"]["end_tick"].asInt(), w1);
            QVERIFY(r.structured["notes"].size() > 0);
            for (const auto& n : r.structured["notes"].asArray()) {
                QVERIFY(n["start"].asInt() >= w0 && n["end"].asInt() <= w1);
                QVERIFY(n["velocity"].asInt() >= 1 && n["velocity"].asInt() <= 127);
            }
        }
    }
    auto early = f.call("arrangement.transition", args({{"boundary_bar", Json(2)}, {"window_beats", Json(8)}}));
    QVERIFY(early.isError && early.text.find("gen.bad_window") != std::string::npos);
}

void TestMcpArrangement::applyChangesOnlyDeclaredParts() {
    mgtest::McpWorkspaceFixture f({{"seven.mgl", kSevenRoles}});
    const auto o = f.open("seven.mgl");
    auto* s = f.ws()->session(o.session);
    const mgl::Project before = s->open.at(o.project).project;
    Json a = target(o);
    a["base_revision"] = Json(o.revision);
    a["changes"] = Json(JsonArray{args({{"track", Json("PAD")}, {"mute", Json(true)}}),
                                  args({{"track", Json("LEAD")}, {"transpose", Json(-12)}, {"velocity_offset", Json(-10)}})});
    auto r = f.call("arrangement.apply", a);
    QVERIFY2(!r.isError, r.text.c_str());
    std::set<std::string> changed, unchanged;
    for (const auto& x : r.structured["scope"]["changed"].asArray()) changed.insert(x.asString());
    for (const auto& x : r.structured["scope"]["unchanged"].asArray()) unchanged.insert(x.asString());
    QVERIFY((changed == std::set<std::string>{"LEAD", "PAD"}));
    QCOMPARE(unchanged.size(), std::size_t{5});
    // independent check on the stored candidate
    const auto& cand = s->candidates.at(r.structured["candidate_id"].asString()).project;
    QCOMPARE(cand.score.tracks.size(), before.score.tracks.size());
    for (std::size_t i = 0; i < cand.score.tracks.size(); ++i) {
        const auto& t = cand.score.tracks[i];
        const bool declared = t.name == "PAD" || t.name == "LEAD";
        QCOMPARE(t == before.score.tracks[i], !declared);
    }
    QVERIFY(cand.score.sections == before.score.sections);
    QCOMPARE(cand.score.chords.size(), before.score.chords.size());
    for (std::size_t i = 0; i < cand.score.tracks.size(); ++i)
        if (cand.score.tracks[i].name == "LEAD")
            for (std::size_t k = 0; k < cand.score.tracks[i].notes.size(); ++k)
                QCOMPARE(cand.score.tracks[i].notes[k].pitch, before.score.tracks[i].notes[k].pitch - 12);
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);  // project unchanged
}

void TestMcpArrangement::applyRefusals() {
    mgtest::McpWorkspaceFixture f({{"seven.mgl", kSevenRoles}});
    const auto o = f.open("seven.mgl");
    auto* s = f.ws()->session(o.session);
    auto apply = [&](const std::string& rev, JsonArray changes) {
        Json a = target(o);
        a["base_revision"] = Json(rev);
        a["changes"] = Json(std::move(changes));
        return f.call("arrangement.apply", a);
    };
    auto stale = apply("r1-" + std::string(64, '0'), {args({{"track", Json("PAD")}, {"mute", Json(true)}})});
    QVERIFY(stale.isError && stale.text.find("stale") != std::string::npos);
    auto unknown = apply(o.revision, {args({{"track", Json("CHOIR")}, {"mute", Json(true)}})});
    QVERIFY(unknown.isError && unknown.text.find("mgl.tx.unknown_track") != std::string::npos);
    auto dup = apply(o.revision, {args({{"track", Json("PAD")}, {"mute", Json(true)}}), args({{"track", Json("PAD")}, {"program", Json(3)}})});
    QVERIFY(dup.isError && dup.text.find("mcp.arrangement.duplicate_track") != std::string::npos);
    auto empty = apply(o.revision, {args({{"track", Json("PAD")}})});
    QVERIFY(empty.isError && empty.text.find("mcp.arrangement.empty_change") != std::string::npos);
    auto range = apply(o.revision, {args({{"track", Json("BASS")}, {"transpose", Json(-48)}})});
    QVERIFY(range.isError && range.text.find("mgl.tx.range") != std::string::npos);
    auto& proj = s->open.at(o.project);
    for (auto& t : proj.project.score.tracks)
        if (t.name == "LEAD") t.locked = true;
    proj.revision = mgl::revisionOf(proj.project);
    auto locked = apply(proj.revision, {args({{"track", Json("PAD")}, {"mute", Json(true)}}), args({{"track", Json("LEAD")}, {"mute", Json(true)}})});
    QVERIFY(locked.isError);
    QVERIFY2(locked.text.find("mgl.tx.locked_track") != std::string::npos, locked.text.c_str());
    QCOMPARE(s->candidates.size(), std::size_t{0});
}

MG_QTEST_MAIN(test_mcp_arrangement, TestMcpArrangement)
#include "test_mcp_arrangement.moc"
