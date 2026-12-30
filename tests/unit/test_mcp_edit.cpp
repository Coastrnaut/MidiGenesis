// MG-194 transactional edit tools. Acceptance: atomic write and stale revision refusal. edit.apply runs an MGL patch through
// the transaction engine on a copy and stores exactly one candidate only when every operation succeeds; every refusal (failing
// operation, locked track, stale base revision, full candidate storage, malformed patch) is checked to leave the session
// byte-identical (candidate ids, revisions, open project revision). edit.preview is compared with the library on a copy and with
// the later apply; edit.undo walks a candidate chain back to the project; edit.compare equals mgl::diffProjects.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

const char* kDuo = R"(MGL 1
COMPOSITION "Edit study"
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
HARMONY { C | F | G | C }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

// Long arpeggio part: transposing it modifies far more than 256 notes.
const char* kLong = R"(MGL 1
COMPOSITION "Long arpeggio"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION A 48 BARS
HARMONY { C | F | G | C }
TRACK ARP { ROLE arpeggio; ENGINE arp_up }
)";

std::string patch(const std::string& rev, const std::string& ops) { return R"({"mgl_patch":1,"base_revision":")" + rev + R"(","ops":[)" + ops + "]}"; }

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

// Everything a refused write could have touched: every candidate (id, parent, revisions) and every open project revision.
std::string snapshot(mgtest::McpWorkspaceFixture& f, const std::string& sid) {
    const mcp::Session* s = f.ws()->session(sid);
    std::string out;
    for (const auto& [id, c] : s->candidates) out += id + "|" + c.parentCandidateId + "|" + c.baseRevision + "|" + c.revision + "|" + mgl::revisionOf(c.project) + "\n";
    for (const auto& [id, p] : s->open) out += id + "|" + p.revision + "|" + mgl::revisionOf(p.project) + "\n";
    return out;
}

bool hasCode(const mgtest::ToolCall& r, const char* code) { return r.isError && r.text.find(code) != std::string::npos; }

}  // namespace

class TestMcpEdit : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void applyIsAtomic();
    void lockedMaterialRefused();  // MG-3558
    void leftOutNotesAreNamed();   // MG-5352
    void refusalsSayHowToGoOn();   // MG-5352
    void staleRevisionRefused();
    void previewMatchesApply();
    void undoChain();
    void compareEqualsLibrary();
    void schemaBounds();
};

void TestMcpEdit::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    struct E { const char* name; mcp::SideEffect se; std::vector<std::string> caps; };
    const E expected[] = {{"edit.preview", mcp::SideEffect::ReadOnly, {"score.read"}},
                          {"edit.apply", mcp::SideEffect::CandidateWrite, {"candidate.write", "score.read"}},
                          {"edit.undo", mcp::SideEffect::CandidateWrite, {"candidate.write"}},
                          {"edit.compare", mcp::SideEffect::ReadOnly, {"score.read"}}};
    for (const auto& e : expected) {
        const auto* t = reg.find(e.name);
        QVERIFY2(t, e.name);
        QCOMPARE(t->sideEffect, e.se);
        QCOMPARE(t->capabilities, e.caps);
        for (unsigned char c : t->title + t->description) QVERIFY2(c < 0x80, e.name);  // ASCII-only (byte-compared goldens)
        QVERIFY(std::find(t->capabilities.begin(), t->capabilities.end(), "project.mutate") == t->capabilities.end());
    }
}

void TestMcpEdit::applyIsAtomic() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    const Json t = target(o);

    auto ok = f.call("edit.apply", with(t, {{"patch", Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","transpose":2})"))}}));
    QVERIFY2(!ok.isError, ok.text.c_str());
    QCOMPARE(f.ws()->session(o.session)->candidates.size(), std::size_t{1});
    QCOMPARE(ok.structured["base_revision"].asString(), o.revision);
    QCOMPARE(ok.structured["parent_candidate_id"].asString(), std::string());
    QVERIFY(!ok.structured["project_changed"].asBool(true));
    QVERIFY(ok.structured["approval"].asString().find("studio") != std::string::npos);
    QCOMPARE(f.ws()->session(o.session)->open.at(o.project).revision, o.revision);  // the project is untouched
    const std::string cid = ok.structured["candidate_id"].asString();
    QCOMPARE(mgl::revisionOf(f.ws()->session(o.session)->candidates.at(cid).project), ok.structured["revision"].asString());

    // Each refusal must leave the session exactly as it was.
    const std::string before = snapshot(f, o.session);
    // (1) second operation fails: the first, valid operation must not survive either
    auto two = f.call("edit.apply", with(t, {{"patch", Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","transpose":3},{"op":"adjust_track","track":"NOPE","mute":true})"))}}));
    QVERIFY2(hasCode(two, "mcp.edit.refused") && two.text.find("mgl.tx.unknown_track") != std::string::npos, two.text.c_str());
    QCOMPARE(snapshot(f, o.session), before);
    // (2) malformed patch
    QVERIFY(hasCode(f.call("edit.apply", with(t, {{"patch", Json("{not a patch")}})), "mcp.edit.bad_patch"));
    QCOMPARE(snapshot(f, o.session), before);
    // (3) locked track (locked in the session's score as the studio does when the user locks a part)
    auto& open = f.ws()->session(o.session)->open.at(o.project);
    open.project.score.tracks[1].locked = true;
    open.revision = mgl::revisionOf(open.project);
    const std::string lockedBefore = snapshot(f, o.session);
    auto locked = f.call("edit.apply", with(t, {{"patch", Json(patch(open.revision, R"({"op":"adjust_track","track":"BASS","mute":true},{"op":"adjust_track","track":"LEAD","transpose":1})"))}}));
    QVERIFY2(hasCode(locked, "mgl.tx.locked_track"), locked.text.c_str());
    QCOMPARE(snapshot(f, o.session), lockedBefore);
    // (4) full candidate storage: refused before any work
    const std::size_t max = f.ws()->limits().maxCandidates;
    for (std::size_t i = f.ws()->session(o.session)->candidates.size(); i < max; ++i) {
        auto c = f.call("edit.apply", with(t, {{"patch", Json(patch(open.revision, R"({"op":"adjust_track","track":"BASS","velocity_offset":)" + std::to_string(i % 20 + 1) + "}"))}}));
        QVERIFY2(!c.isError, c.text.c_str());
    }
    const std::string full = snapshot(f, o.session);
    auto over = f.call("edit.apply", with(t, {{"patch", Json(patch(open.revision, R"({"op":"adjust_track","track":"BASS","mute":true})"))}}));
    QVERIFY2(hasCode(over, "mcp.workspace.too_many_candidates"), over.text.c_str());
    QCOMPARE(snapshot(f, o.session), full);
}

// MG-3558: every tool that stores a candidate compares it with its base: a locked section and a region lock refuse a change of
// the whole track, with the track, the bars and the lock in the text; the preview says the same; nothing is stored.
void TestMcpEdit::lockedMaterialRefused() {
    struct Case {
        const char* words;
        void (*lock)(Composition&);
    };
    const Case cases[] = {{"section 'A' (bars 1-4) is locked (track 'BASS' would change in", [](Composition& c) { c.sections[0].locked = true; }},
                          {"region lock rl1 (bar 2, reason: keep the bass) is set (track 'BASS' would change in bar 2)", [](Composition& c) {
                               RegionLock l;
                               l.id = "rl1";
                               l.start = 1920;
                               l.end = 3840;
                               l.reason = "keep the bass";
                               QVERIFY(setRegionLocks(c, {l}).ok());
                           }}};
    const std::string who = "Only the person can unlock it: ask them, or change another part.";  // MG-5352
    for (const Case& k : cases) {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        const auto o = f.open("duo.mgl");
        const Json t = target(o);
        auto& open = f.ws()->session(o.session)->open.at(o.project);
        k.lock(open.project.score);
        open.revision = mgl::revisionOf(open.project);
        const std::string before = snapshot(f, o.session);
        const std::string louder = patch(open.revision, R"({"op":"adjust_track","track":"BASS","velocity_offset":5})");
        auto applied = f.call("edit.apply", with(t, {{"patch", Json(louder)}}));
        QVERIFY2(hasCode(applied, "mcp.edit.refused") && applied.text.find("locks.refused") != std::string::npos, applied.text.c_str());
        QVERIFY2(applied.text.find(k.words) != std::string::npos, applied.text.c_str());
        QCOMPARE(snapshot(f, o.session), before);
        auto shown = f.call("edit.preview", with(t, {{"patch", Json(louder)}}));
        QVERIFY2(!shown.isError && !shown.structured["ok"].asBool(true), shown.text.c_str());
        QCOMPARE(shown.structured["refusal"]["code"].asString(), std::string("mcp.edit.refused"));
        QVERIFY2(shown.structured["refusal"]["message"].asString().find(k.words) != std::string::npos, shown.structured.dump().c_str());
        QCOMPARE(shown.structured["revision"].asString(), std::string());
        // the other doors
        auto created = f.call("candidate.create", with(t, {{"transaction", Json(louder)}}));
        QVERIFY2(hasCode(created, "locks.refused"), created.text.c_str());
        auto arranged = f.call("arrangement.apply", with(t, {{"base_revision", Json(open.revision)},
                                                             {"changes", Json(JsonArray{args({{"track", Json("BASS")}, {"velocity_offset", Json(5)}})})}}));
        QVERIFY2(hasCode(arranged, "locks.refused"), arranged.text.c_str());
        for (const std::string& text : {applied.text, shown.structured["refusal"]["message"].asString(), created.text, arranged.text})
            QVERIFY2(text.find(who) != std::string::npos, text.c_str());
        // a plan in another key over the song: the locked bars would stand in that key
        std::string inG = kDuo;
        inG.replace(inG.find("C_MAJOR"), 7, "G_MAJOR");
        auto compiled = f.call("mgl.compile_candidate", with(t, {{"source", Json(inG)}}));
        QVERIFY2(hasCode(compiled, "mcp.compile.locked") && compiled.text.find("its key would change from bar") != std::string::npos, compiled.text.c_str());
        QVERIFY2(compiled.text.find(who) != std::string::npos, compiled.text.c_str());
        QCOMPARE(snapshot(f, o.session), before);
    }
    // A locked note in an unlocked track is kept, and the rest of the track changes.
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    auto& open = f.ws()->session(o.session)->open.at(o.project);
    Note& first = open.project.score.tracks[0].notes.front();
    first.locked = true;
    const Note kept = first;
    open.revision = mgl::revisionOf(open.project);
    auto r = f.call("edit.apply", with(target(o), {{"patch", Json(patch(open.revision, R"({"op":"adjust_track","track":"BASS","velocity_offset":5})"))}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const auto& notes = f.ws()->session(o.session)->candidates.at(r.structured["candidate_id"].asString()).project.score.tracks[0].notes;
    QVERIFY(std::find(notes.begin(), notes.end(), kept) != notes.end());
    QVERIFY(notes.back().velocity != open.project.score.tracks[0].notes.back().velocity);
}

// MG-5352: a new note that meets a locked note of the same pitch is left out, and every tool that writes bars again names it.
void TestMcpEdit::leftOutNotesAreNamed() {
    const char* plan = R"(MGL 1
COMPOSITION "Left out"
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
HARMONY { C | F | G | C }
THEME MAIN { MOTIF E5 G5 R A5; RHYTHM 1/4 1/8 1/8 1/2 }
TRACK BASS { ROLE bass; ENGINE bass_octave; REGISTER C2..C3 }
TRACK MEL { ROLE lead; THEME MAIN }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
)";
    const auto bass = [](const std::string& rev) { return patch(rev, R"({"op":"regenerate_phrase","track":"BASS","seed":5,"section":"A"})"); };
    const auto region = [](const std::string& rev, const char* track, const char* strategy) {
        return args({{"base_revision", Json(rev)}, {"track", Json(track)}, {"strategy", Json(strategy)}, {"seed", Json(5)}, {"section", Json("A")}});
    };
    const auto motif = [](const std::string& rev) {
        return args({{"base_revision", Json(rev)}, {"theme", Json("MAIN")}, {"motif", Json(JsonArray{Json("C5"), Json("D5")})},
                     {"rhythm", Json(JsonArray{Json("1/2"), Json("1/2")})}});
    };
    struct Case { const char *name, *tool, *track; std::function<Json(const std::string&)> ask; };
    const Case cases[] = {
        {"candidate.create", "candidate.create", "BASS", [&](const std::string& rev) { return args({{"transaction", Json(bass(rev))}}); }},
        {"edit.apply", "edit.apply", "BASS", [&](const std::string& rev) { return args({{"patch", Json(bass(rev))}}); }},
        {"generator.apply", "generator.apply", "BASS", [&](const std::string& rev) { return region(rev, "BASS", "bass_walking"); }},
        {"rhythm.apply", "rhythm.apply", "DRUMS", [&](const std::string& rev) { return region(rev, "DRUMS", "drums_breakbeat"); }},
        {"melody.apply_motif", "melody.apply_motif", "MEL", motif},
        {"melody.apply_motif, one cell", "melody.apply_motif", "MEL",
         [&](const std::string& rev) { return with(motif(rev), {{"track", Json("MEL")}, {"section", Json("A")}}); }},
    };
    for (const auto& c : cases) {
        mgtest::McpWorkspaceFixture f({{"p.mgl", plan}});
        const auto o = f.open("p.mgl");
        const auto ask = [&](const char* tool, Json a) {
            a["session_id"] = Json(o.session);
            a["project_id"] = Json(o.project);
            return f.call(tool, a);
        };
        const auto trackOf = [&](mgl::Project& p) -> Track& {
            return *std::find_if(p.score.tracks.begin(), p.score.tracks.end(), [&](const Track& t) { return t.name == c.track; });
        };
        // Nothing is locked: nothing is left out for a kept note, and the answer has no list.
        const auto free = ask(c.tool, c.ask(o.revision));
        QVERIFY2(!free.isError, (std::string(c.name) + ": " + free.text).c_str());
        QVERIFY2(!free.structured.contains("dropped_notes") && !free.structured.contains("dropped_note_count"), c.name);
        mgl::Project made = f.ws()->session(o.session)->candidates.at(free.structured["candidate_id"].asString()).project;
        QVERIFY2(!trackOf(made).notes.empty(), c.name);
        const Note first = trackOf(made).notes.front();

        // The person locks a note of the pitch and time of the first new note: that new note is left out, and the answer says so.
        auto& open = f.ws()->session(o.session)->open.at(o.project);
        Note mine = first;
        mine.id = open.project.score.allocateId();
        mine.locked = true;
        trackOf(open.project).notes = {mine};
        open.revision = mgl::revisionOf(open.project);
        const auto r = ask(c.tool, c.ask(open.revision));
        QVERIFY2(!r.isError, (std::string(c.name) + ": " + r.text).c_str());
        QVERIFY2(r.structured["dropped_notes"].isArray() && !r.structured["dropped_notes"].asArray().empty(), c.name);
        const auto& list = r.structured["dropped_notes"].asArray();
        QCOMPARE(r.structured["dropped_note_count"].asInt(), static_cast<std::int64_t>(list.size()));
        const auto at = open.project.score.timeMap.positionAt(first.start);
        QCOMPARE(list[0]["track"].asString(), std::string(c.track));
        QCOMPARE(list[0]["bar"].asInt(), std::int64_t{at.bar + 1});
        QCOMPARE(list[0]["beat"].asInt(), std::int64_t{at.beat + 1});
        QCOMPARE(list[0]["pitch"].asInt(), std::int64_t{first.pitch});
        QCOMPARE(list[0]["reason"].asString(), std::string(mgl::kDroppedOverlapReason));

        // The preview names the same notes as the edit, and both the ones that the engine itself reports (as the command line does).
        if (std::string(c.tool) != "edit.apply") continue;
        const auto pv = ask("edit.preview", c.ask(open.revision));
        QVERIFY2(pv.structured["ok"].asBool(false), pv.text.c_str());
        QCOMPARE(pv.structured["dropped_notes"].dump(), r.structured["dropped_notes"].dump());
        QCOMPARE(pv.structured["dropped_note_count"].asInt(), r.structured["dropped_note_count"].asInt());
        mgl::Project copy = open.project;
        const auto receipt = mgl::applyTransaction(copy, *mgl::loadTransactionJson(bass(open.revision)).transaction);
        QCOMPARE(receipt.droppedOverlaps.size(), list.size());
    }
}

// MG-5352: a refusal keeps the advice of its message; a lock says who can unlock it.
void TestMcpEdit::refusalsSayHowToGoOn() {
    const char* who = "Only the person can unlock it: ask them, or change another part.";
    const std::string ops = R"({"op":"regenerate_phrase","track":"BASS","seed":5,"section":"A"})";
    struct Case { const char *code, *advice; std::function<void(Composition&)> lock; };
    const Case cases[] = {{"mgl.tx.locked_track", "unlock the track first", [](Composition& c) { c.tracks[0].locked = true; }},
                          {"mgl.tx.locked_section", "unlock the section first", [](Composition& c) { c.sections[0].locked = true; }}};
    for (const auto& c : cases) {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        const auto o = f.open("duo.mgl");
        auto& open = f.ws()->session(o.session)->open.at(o.project);
        c.lock(open.project.score);
        open.revision = mgl::revisionOf(open.project);
        const std::string before = snapshot(f, o.session);
        const Json t = target(o);
        const auto applied = f.call("edit.apply", with(t, {{"patch", Json(patch(open.revision, ops))}}));
        const auto created = f.call("candidate.create", with(t, {{"transaction", Json(patch(open.revision, ops))}}));
        const auto pv = f.call("edit.preview", with(t, {{"patch", Json(patch(open.revision, ops))}}));
        QVERIFY2(hasCode(applied, "mcp.edit.refused") && hasCode(created, "mcp.workspace.transaction_refused"), (applied.text + " / " + created.text).c_str());
        for (const std::string& text : {applied.text, created.text, pv.structured["refusal"]["message"].asString()})
            QVERIFY2(text.find(c.code) != std::string::npos && text.find(c.advice) != std::string::npos && text.find(who) != std::string::npos, text.c_str());
        QCOMPARE(snapshot(f, o.session), before);
    }
    // Another reason: its advice, and no word about unlocking.
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    const auto stale = f.call("edit.apply", with(target(o), {{"patch", Json(patch("r1-" + std::string(64, '0'), ops))}}));
    QVERIFY2(hasCode(stale, "mcp.edit.stale_revision: mgl.tx.stale_revision: ") && stale.text.find("; reload the project and prepare the patch again") != std::string::npos, stale.text.c_str());
    QVERIFY2(stale.text.find("unlock") == std::string::npos, stale.text.c_str());
}

void TestMcpEdit::staleRevisionRefused() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    const Json t = target(o);
    auto c1 = f.call("edit.apply", with(t, {{"patch", Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","transpose":2})"))}}));
    QVERIFY(!c1.isError);
    const std::string cid = c1.structured["candidate_id"].asString();
    const std::string before = snapshot(f, o.session);
    // the project revision is not the candidate's revision: a patch prepared against the project is stale for the candidate
    auto stale = f.call("edit.apply", with(t, {{"candidate_id", Json(cid)}, {"patch", Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","mute":true})"))}}));
    QVERIFY2(hasCode(stale, "mcp.edit.stale_revision"), stale.text.c_str());
    QCOMPARE(snapshot(f, o.session), before);
    auto zero = f.call("edit.apply", with(t, {{"patch", Json(patch("r1-" + std::string(64, '0'), R"({"op":"adjust_track","track":"BASS","mute":true})"))}}));
    QVERIFY(hasCode(zero, "mcp.edit.stale_revision"));
    QCOMPARE(snapshot(f, o.session), before);
    // the preview reports the same refusal as data and stores nothing
    auto pv = f.call("edit.preview", with(t, {{"candidate_id", Json(cid)}, {"patch", Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","mute":true})"))}}));
    QVERIFY2(!pv.isError, pv.text.c_str());
    QVERIFY(!pv.structured["ok"].asBool(true));
    QCOMPARE(pv.structured["refusal"]["code"].asString(), std::string("mcp.edit.stale_revision"));
    QCOMPARE(snapshot(f, o.session), before);
    // stale undo
    auto undo = f.call("edit.undo", args({{"session_id", Json(o.session)}, {"candidate_id", Json(cid)}, {"expected_revision", Json(o.revision)}}));
    QVERIFY2(hasCode(undo, "mcp.edit.stale_revision"), undo.text.c_str());
    QCOMPARE(snapshot(f, o.session), before);
}

void TestMcpEdit::previewMatchesApply() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    const Json t = target(o);
    const std::string p = patch(o.revision, R"({"op":"revise_chord","harmony":"main","bar":2,"chords":["Dm"]},{"op":"adjust_track","track":"BASS","transpose":-2})");
    const std::string before = snapshot(f, o.session);
    auto pv = f.call("edit.preview", with(t, {{"patch", Json(p)}}));
    QVERIFY2(!pv.isError && pv.structured["ok"].asBool(), pv.text.c_str());
    QCOMPARE(snapshot(f, o.session), before);  // nothing stored
    // library oracle on a copy
    mgl::Project copy = f.ws()->session(o.session)->open.at(o.project).project;
    auto tx = mgl::loadTransactionJson(p);
    QVERIFY(tx.ok());
    auto receipt = mgl::applyTransaction(copy, *tx.transaction);
    QVERIFY(receipt.ok);
    QCOMPARE(pv.structured["revision"].asString(), receipt.afterRevision);
    QCOMPARE(pv.structured["summary"]["notes_added"].asInt(), static_cast<std::int64_t>(receipt.diff.notesAdded.size()));
    QCOMPARE(pv.structured["summary"]["notes_removed"].asInt(), static_cast<std::int64_t>(receipt.diff.notesRemoved.size()));
    QCOMPARE(pv.structured["summary"]["chords_changed"].asInt(), static_cast<std::int64_t>(receipt.diff.chordsChanged.size()));
    auto ap = f.call("edit.apply", with(t, {{"patch", Json(p)}}));
    QVERIFY(!ap.isError);
    QCOMPARE(ap.structured["revision"].asString(), pv.structured["revision"].asString());
    QCOMPARE(ap.structured["summary"].dump(), pv.structured["summary"].dump());
    // unknown candidate is a tool error, not a preview refusal
    QVERIFY(hasCode(f.call("edit.preview", with(t, {{"candidate_id", Json("c_" + std::string(32, 'a'))}, {"patch", Json(p)}})), "mcp.workspace.unknown_candidate"));
}

void TestMcpEdit::undoChain() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    const Json t = target(o);
    auto c1 = f.call("edit.apply", with(t, {{"patch", Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","transpose":2})"))}}));
    QVERIFY(!c1.isError);
    const std::string id1 = c1.structured["candidate_id"].asString(), rev1 = c1.structured["revision"].asString();
    auto c2 = f.call("edit.apply", with(t, {{"candidate_id", Json(id1)}, {"patch", Json(patch(rev1, R"({"op":"adjust_track","track":"LEAD","mute":true})"))}}));
    QVERIFY2(!c2.isError, c2.text.c_str());
    QCOMPARE(c2.structured["parent_candidate_id"].asString(), id1);
    QCOMPARE(c2.structured["base_revision"].asString(), rev1);
    const std::string id2 = c2.structured["candidate_id"].asString(), rev2 = c2.structured["revision"].asString();
    const Json sid = Json(o.session);

    const std::string before = snapshot(f, o.session);
    auto desc = f.call("edit.undo", args({{"session_id", sid}, {"candidate_id", Json(id1)}, {"expected_revision", Json(rev1)}}));
    QVERIFY2(hasCode(desc, "mcp.edit.has_descendants"), desc.text.c_str());
    QCOMPARE(snapshot(f, o.session), before);

    auto u2 = f.call("edit.undo", args({{"session_id", sid}, {"candidate_id", Json(id2)}, {"expected_revision", Json(rev2)}}));
    QVERIFY2(!u2.isError, u2.text.c_str());
    QCOMPARE(u2.structured["undone_candidate_id"].asString(), id2);
    QCOMPARE(u2.structured["restored"]["candidate_id"].asString(), id1);
    QCOMPARE(u2.structured["restored"]["revision"].asString(), rev1);
    QVERIFY(!u2.structured["project_changed"].asBool(true));
    auto u1 = f.call("edit.undo", args({{"session_id", sid}, {"candidate_id", Json(id1)}, {"expected_revision", Json(rev1)}}));
    QVERIFY2(!u1.isError, u1.text.c_str());
    QCOMPARE(u1.structured["restored"]["candidate_id"].asString(), std::string());
    QCOMPARE(u1.structured["restored"]["revision"].asString(), o.revision);
    QVERIFY(f.ws()->session(o.session)->candidates.empty());
    QVERIFY(hasCode(f.call("edit.undo", args({{"session_id", sid}, {"candidate_id", Json(id1)}, {"expected_revision", Json(rev1)}})), "mcp.workspace.unknown_candidate"));
    // ids are per session: another session cannot undo
    auto other = f.call("workspace.open_session", Json::object());
    auto c3 = f.call("edit.apply", with(t, {{"patch", Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","mute":true})"))}}));
    QVERIFY(!c3.isError);
    QVERIFY(hasCode(f.call("edit.undo", args({{"session_id", other.structured["session_id"]}, {"candidate_id", c3.structured["candidate_id"]}, {"expected_revision", c3.structured["revision"]}})), "mcp.workspace.unknown_candidate"));
}

void TestMcpEdit::compareEqualsLibrary() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}, {"small.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("duo.mgl");
    const Json t = target(o);
    auto c1 = f.call("edit.apply", with(t, {{"patch", Json(patch(o.revision, R"({"op":"revise_chord","harmony":"main","bar":3,"chords":["Em"]},{"op":"adjust_track","track":"LEAD","transpose":5})"))}}));
    QVERIFY(!c1.isError);
    const std::string id1 = c1.structured["candidate_id"].asString();
    auto cmp = f.call("edit.compare", with(t, {{"to_candidate_id", Json(id1)}}));
    QVERIFY2(!cmp.isError, cmp.text.c_str());
    const auto* s = f.ws()->session(o.session);
    const auto d = mgl::diffProjects(s->open.at(o.project).project, s->candidates.at(id1).project);
    QCOMPARE(cmp.structured["from_revision"].asString(), o.revision);
    QCOMPARE(cmp.structured["to_revision"].asString(), c1.structured["revision"].asString());
    QVERIFY(!cmp.structured["identical"].asBool(true));
    const Json& sm = cmp.structured["summary"];
    QCOMPARE(sm["notes_added"].asInt(), static_cast<std::int64_t>(d.notesAdded.size()));
    QCOMPARE(sm["notes_removed"].asInt(), static_cast<std::int64_t>(d.notesRemoved.size()));
    QCOMPARE(sm["notes_modified"].asInt(), static_cast<std::int64_t>(d.notesModified.size()));
    QCOMPARE(sm["chords_changed"].asInt(), static_cast<std::int64_t>(d.chordsChanged.size()));
    QCOMPARE(sm["tracks_changed"].size(), d.tracksChanged.size());
    QVERIFY(sm["note_ids"]["modified"].size() == std::min<std::size_t>(d.notesModified.size(), 256));
    QCOMPARE(sm.dump(), c1.structured["summary"].dump());  // same difference as recorded when the candidate was made
    auto self = f.call("edit.compare", with(t, {{"from_candidate_id", Json(id1)}, {"to_candidate_id", Json(id1)}}));
    QVERIFY(!self.isError && self.structured["identical"].asBool());
    // a candidate of another project is refused
    Json a = args({{"session_id", Json(o.session)}});
    std::string other;
    const auto listed = f.call("workspace.list_projects", a);
    for (const auto& p : listed.structured["projects"].asArray())
        if (p["name"].asString() == "small.mgl") other = p["project_id"].asString();
    auto openOther = f.call("workspace.open_project", with(a, {{"project_id", Json(other)}}));
    QVERIFY2(!openOther.isError, openOther.text.c_str());
    QVERIFY(hasCode(f.call("edit.compare", args({{"session_id", Json(o.session)}, {"project_id", Json(other)}, {"to_candidate_id", Json(id1)}})), "mcp.edit.project_mismatch"));
    QVERIFY(hasCode(f.call("edit.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(other)}, {"candidate_id", Json(id1)},
                                               {"patch", Json(patch(c1.structured["revision"].asString(), R"({"op":"adjust_track","track":"BASS","mute":true})"))}})), "mcp.edit.project_mismatch"));
}

void TestMcpEdit::schemaBounds() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}, {"long.mgl", kLong}});
    const auto o = f.open("duo.mgl");
    // patch format bounds: zero operations and more than 256 operations are malformed patches; nothing is stored
    const std::string before = snapshot(f, o.session);
    QVERIFY(hasCode(f.call("edit.apply", with(target(o), {{"patch", Json(R"({"mgl_patch":1,"base_revision":")" + o.revision + R"(","ops":[]})")}})), "mcp.edit.bad_patch"));
    std::string many;
    for (int i = 0; i < 257; ++i) many += std::string(i ? "," : "") + R"({"op":"adjust_track","track":"BASS","mute":true})";
    QVERIFY(hasCode(f.call("edit.apply", with(target(o), {{"patch", Json(patch(o.revision, many))}})), "mcp.edit.bad_patch"));
    QCOMPARE(snapshot(f, o.session), before);
    // comparison id lists are capped at 256 and flagged
    Json a = args({{"session_id", Json(o.session)}});
    const auto listed = f.call("workspace.list_projects", a);
    std::string lid;
    for (const auto& p : listed.structured["projects"].asArray())
        if (p["name"].asString() == "long.mgl") lid = p["project_id"].asString();
    auto opened = f.call("workspace.open_project", with(a, {{"project_id", Json(lid)}}));
    QVERIFY2(!opened.isError, opened.text.c_str());
    const Json lt = args({{"session_id", Json(o.session)}, {"project_id", Json(lid)}});
    auto big = f.call("edit.apply", with(lt, {{"patch", Json(patch(opened.structured["revision"].asString(), R"({"op":"adjust_track","track":"ARP","transpose":2})"))}}));
    QVERIFY2(!big.isError, big.text.c_str());
    auto cmp = f.call("edit.compare", with(lt, {{"to_candidate_id", big.structured["candidate_id"]}}));
    QVERIFY2(!cmp.isError, cmp.text.c_str());
    QVERIFY2(cmp.structured["summary"]["notes_modified"].asInt() > 256, cmp.text.substr(0, 300).c_str());
    QCOMPARE(cmp.structured["summary"]["note_ids"]["modified"].size(), std::size_t{256});
    QVERIFY(cmp.structured["summary"]["truncated"].asBool());
    QVERIFY(f.call("edit.apply", with(target(o), {{"patch", Json(std::string(262145, ' '))}})).isError);
    QVERIFY(f.call("edit.apply", with(target(o), {{"path", Json("C:/x.mgl")}, {"patch", Json("{}")}})).isError);
    QVERIFY(f.call("edit.undo", args({{"session_id", Json(o.session)}, {"candidate_id", Json("../../etc")}, {"expected_revision", Json(o.revision)}})).isError);
}

MG_QTEST_GUILESS_MAIN(test_mcp_edit, TestMcpEdit)
#include "test_mcp_edit.moc"
