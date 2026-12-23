// MG-2362 (extends MG-188): harmony.apply returns, for every section that uses the revised harmony, the planned cadence
// (chord numerals), the cadence the ensemble plays (the MG-1985 reading of all pitched parts) and the section harmony's
// CADENCE goal, before and after; preview: true returns them without storing a candidate.
// backlog.r8_089.ac01 runs ensembleCadence, backlog.r8_089.ac02 runs previewAgainstGoal. Planted projects only, offline.
#include "mg_test_main.h"
#include <QtTest>

#include <string>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
using mgtest::args;

namespace {

std::string plan(const std::string& harmony, const std::string& extra = "") {
    return "MGL 1\nCOMPOSITION \"Cadence rows\"\nTEMPO 120\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { " + harmony + " }\n" + extra +
           "TRACK BASS { ENGINE bass_octave; ROLE BASS }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n";
}

Json revision(int bar, std::initializer_list<const char*> chords) {
    JsonArray a;
    for (const char* c : chords) a.emplace_back(c);
    return args({{"bar", Json(bar)}, {"chords", Json(std::move(a))}});
}

// Replaces the notes with a planted texture: C major for bars 1-3 and the first half of bar 4, then F (IV) on beat 3
// and G (V) on beat 4 of bar 4, bass and pad together; `silentEnd` leaves the last beat empty.
void plantEnsemble(mcp::Session& s, const std::string& pid, bool silentEnd = false) {
    auto& op = s.open.at(pid);
    auto& score = op.project.score;
    const Tick q = score.timeMap.ppq();
    auto chord = [&](Tick at, Tick len, int bass, std::initializer_list<int> upper) {
        for (auto& t : score.tracks) {
            if (t.name == "BASS") t.notes.push_back(Note{0, at, len, bass, 90});
            if (t.name == "PAD")
                for (int p : upper) t.notes.push_back(Note{0, at, len, p, 70});
        }
    };
    for (auto& t : score.tracks) t.notes.clear();
    for (int bar = 0; bar < 3; ++bar) chord(bar * 4 * q, 4 * q, 36, {60, 64, 67});
    chord(12 * q, 2 * q, 36, {60, 64, 67});
    chord(14 * q, q, 41, {65, 69, 72});
    if (!silentEnd) chord(15 * q, q, 43, {67, 71, 74});
    op.revision = mgl::revisionOf(op.project);
}

Json applyArgs(const mgtest::McpWorkspaceFixture::Opened& o, const std::string& rev, Json revisions, bool preview = false) {
    Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(rev)}, {"harmony", Json("main")},
                   {"revisions", std::move(revisions)}});
    if (preview) a["preview"] = Json(true);
    return a;
}

}  // namespace

class Mg2362HarmonyCadenceCheck : public QObject {
    Q_OBJECT
private slots:
    void ensembleCadence();
    void previewAgainstGoal();
};

void Mg2362HarmonyCadenceCheck::ensembleCadence() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", plan("I | IV | V | I")}});
    const auto o = f.open("a.mgl");
    auto* s = f.ws()->session(o.session);
    plantEnsemble(*s, o.project);
    const std::string rev = s->open.at(o.project).revision;
    auto r = f.call("harmony.apply", applyArgs(o, rev, Json(JsonArray{revision(3, {"V7"})})));
    QVERIFY2(!r.isError, r.text.c_str());
    QVERIFY(r.structured["candidate_id"].isString());
    const auto& rows = r.structured["cadence"].asArray();
    QCOMPARE(rows.size(), std::size_t(1));
    const Json& a = rows[0];
    QCOMPARE(a["section"].asString(), std::string("A"));
    QCOMPARE(a["last_bar"].asInt(), std::int64_t(4));
    QCOMPARE(a["planned"]["before"].asString(), std::string("authentic"));
    QCOMPARE(a["planned"]["after"].asString(), std::string("authentic"));
    QVERIFY2(a["ensemble"]["before"].asString() == "HC", a.dump().c_str());
    QCOMPARE(a["ensemble"]["after"].asString(), std::string("HC"));
    QCOMPARE(a["agrees"]["before"].asBool(true), false);
    QCOMPARE(a["agrees"]["after"].asBool(true), false);
    QCOMPARE(a["notes_changed"].asBool(true), false);
    QCOMPARE(a["note"].asString(), std::string("notes unchanged: regenerate to hear the revision"));
    QVERIFY(a["goal"].isNull());
    QVERIFY(a["goal_met"].isNull());
    QCOMPARE(r.structured["truncated"].asBool(true), false);
    QVERIFY(r.structured["cadence_note"].asString().find("not a quality judgement") != std::string::npos);

    // A planned V-I that the ensemble also plays agrees (the reading is not constant).
    mgtest::McpWorkspaceFixture g({{"a.mgl", plan("I | IV | V | I")}});
    const auto og = g.open("a.mgl");
    auto ra = g.call("harmony.apply", applyArgs(og, og.revision, Json(JsonArray{revision(2, {"ii"})})));
    QVERIFY2(!ra.isError, ra.text.c_str());
    const Json& b = ra.structured["cadence"].asArray()[0];
    QCOMPARE(b["planned"]["before"].asString(), std::string("authentic"));
    QVERIFY2(b["ensemble"]["before"].asString() == "PAC" || b["ensemble"]["before"].asString() == "IAC", b.dump().c_str());
    QCOMPARE(b["agrees"]["before"].asBool(false), true);

    // Silent at the section end: unknown, reason silent, never agrees.
    mgtest::McpWorkspaceFixture h({{"a.mgl", plan("I | IV | V | I")}});
    const auto oh = h.open("a.mgl");
    auto* sh = h.ws()->session(oh.session);
    plantEnsemble(*sh, oh.project, true);
    auto rs = h.call("harmony.apply", applyArgs(oh, sh->open.at(oh.project).revision, Json(JsonArray{revision(3, {"V7"})})));
    QVERIFY2(!rs.isError, rs.text.c_str());
    const Json& c = rs.structured["cadence"].asArray()[0];
    QVERIFY2(c["ensemble"]["before"].asString() == "unknown", c.dump().c_str());
    QCOMPARE(c["ensemble"]["reason"]["before"].asString(), std::string("silent"));
    QCOMPARE(c["agrees"]["before"].asBool(true), false);
}

void Mg2362HarmonyCadenceCheck::previewAgainstGoal() {
    {
        // A six-bar harmony on a four-bar section: the plan's cadence bar (harmony bars 5-6, V-I) stays valid while the
        // section's own ending (harmony bars 3-4) moves from V-I to V-vi.
        mgtest::McpWorkspaceFixture f({{"a.mgl", plan("I | IV | V | I | V | I; CADENCE AUTHENTIC")}});
        const auto o = f.open("a.mgl");
        auto* s = f.ws()->session(o.session);
        const auto count = s->candidates.size();
        auto r = f.call("harmony.apply", applyArgs(o, o.revision, Json(JsonArray{revision(4, {"vi"})}), true));
        QVERIFY2(!r.isError, r.text.c_str());
        QCOMPARE(s->candidates.size(), count);
        QVERIFY(!r.structured.contains("candidate_id"));
        QVERIFY(!r.structured.contains("revision"));
        QCOMPARE(r.structured["preview"].asBool(false), true);
        QCOMPARE(r.structured["base_revision"].asString(), o.revision);
        QVERIFY(r.structured["chords_changed"].asInt() >= 1);
        const Json& a = r.structured["cadence"].asArray()[0];
        QCOMPARE(a["goal"].asString(), std::string("authentic"));
        QCOMPARE(a["planned"]["before"].asString(), std::string("authentic"));
        QCOMPARE(a["planned"]["after"].asString(), std::string("deceptive"));
        QCOMPARE(a["goal_met"]["before"].asBool(false), true);
        QCOMPARE(a["goal_met"]["after"].asBool(true), false);
        // The project itself is unchanged.
        QCOMPARE(s->open.at(o.project).revision, o.revision);
    }
    {  // a revision that breaks the plan's own cadence goal is refused in preview exactly as without it (FR-003)
        mgtest::McpWorkspaceFixture f({{"a.mgl", plan("I | IV | V | I; CADENCE AUTHENTIC")}});
        const auto o = f.open("a.mgl");
        auto pv = f.call("harmony.apply", applyArgs(o, o.revision, Json(JsonArray{revision(4, {"vi"})}), true));
        auto ap = f.call("harmony.apply", applyArgs(o, o.revision, Json(JsonArray{revision(4, {"vi"})})));
        QVERIFY(pv.isError && ap.isError);
        QVERIFY2(pv.text.find("mgl.harm.cadence_mismatch") != std::string::npos, pv.text.c_str());
        QCOMPARE(pv.text, ap.text);
    }
    {  // no goal: goal and goal_met null
        mgtest::McpWorkspaceFixture f({{"a.mgl", plan("I | IV | V | I")}});
        const auto o = f.open("a.mgl");
        auto r = f.call("harmony.apply", applyArgs(o, o.revision, Json(JsonArray{revision(4, {"vi"})}), true));
        QVERIFY2(!r.isError, r.text.c_str());
        const Json& a = r.structured["cadence"].asArray()[0];
        QVERIFY(a["goal"].isNull());
        QVERIFY(a["goal_met"].isNull());
    }
    {  // CADENCE ... AT BAR 2 is read at bar 2 (IV-I plagal there), not at the section end (V-I authentic)
        mgtest::McpWorkspaceFixture f({{"a.mgl", plan("IV | I | V | I; CADENCE PLAGAL AT BAR 2")}});
        const auto o = f.open("a.mgl");
        auto r = f.call("harmony.apply", applyArgs(o, o.revision, Json(JsonArray{revision(3, {"V7"})}), true));
        QVERIFY2(!r.isError, r.text.c_str());
        const Json& a = r.structured["cadence"].asArray()[0];
        QCOMPARE(a["planned"]["before"].asString(), std::string("plagal"));
        QCOMPARE(a["goal"].asString(), std::string("plagal"));
        QCOMPARE(a["goal_met"]["before"].asBool(false), true);
    }
    {  // two goals: the last one counts
        mgtest::McpWorkspaceFixture f({{"a.mgl", plan("I | IV | V | I; CADENCE HALF AT BAR 3; CADENCE AUTHENTIC")}});
        const auto o = f.open("a.mgl");
        auto r = f.call("harmony.apply", applyArgs(o, o.revision, Json(JsonArray{revision(2, {"ii"})}), true));
        QVERIFY2(!r.isError, r.text.c_str());
        QCOMPARE(r.structured["cadence"].asArray()[0]["goal"].asString(), std::string("authentic"));
    }
    {  // a locked bar is refused before any preview
        mgtest::McpWorkspaceFixture f({{"a.mgl", plan("I | IV | V | I; CADENCE AUTHENTIC; LOCK BAR 4")}});
        const auto o = f.open("a.mgl");
        auto r = f.call("harmony.apply", applyArgs(o, o.revision, Json(JsonArray{revision(4, {"vi"})}), true));
        QVERIFY(r.isError);
        QVERIFY2(r.text.find("mcp.harmony.locked_bar") != std::string::npos, r.text.c_str());
    }
}

MG_QTEST_GUILESS_MAIN(mg2362_harmony_cadence_check, Mg2362HarmonyCadenceCheck)
#include "mg2362_harmony_cadence_check.moc"
