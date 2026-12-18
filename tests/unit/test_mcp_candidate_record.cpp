// MG-3590 (US3, T011): candidate.create, candidate.list and edit.apply return each session candidate's MG-3578 record
// (id = record hash, parent ids, tool, base revision as base token, base and result hashes, scope, added and removed
// ids, approval not set); a chained candidate names its parent's record; candidate.discard keeps working; argument names
// and the tool count of the candidate tools are unchanged. No candidate tool applies a candidate to a song. Synthetic
// MGL only, no provider. T019 (FR-008): an AI caller (a role tool loop, or the stdio client) is refused song.merge and
// song.promote with mcp.tool.host_control_closed; a server the person started with --grant-merge lets the call reach the
// tool; the person's own call reaches it; the candidate tools are still exactly create, list and discard. T015 (FR-009,
// FR-013, SC-004): melody.apply_motif on one cell of a shared theme clones the theme first and changes no note outside
// the cell; a cell that plays the theme through a phrase is refused with mgl.clone.via_phrase and stages nothing.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mcp/write_class.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {
const char* kDuo = R"(MGL 1
COMPOSITION "Record study"
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
HARMONY { C | F | G | C }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

const char* kShared = R"(MGL 1
COMPOSITION "Shared hook"
KEY C_MAJOR
TEMPO 120
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
PHRASE CALL { HOOK; HOOK }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK PAD { ROLE PAD; THEME HOOK }
TRACK ECHO { ROLE LEAD; THEME CALL }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
)";

// (track, start, duration, pitch, velocity) of every note, optionally leaving out one track's notes in [from, to).
std::vector<std::tuple<std::string, long long, long long, int, int>> notesOutside(const Composition& c, const std::string& track, long long from,
                                                                                   long long to) {
    std::vector<std::tuple<std::string, long long, long long, int, int>> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (!(t.name == track && n.start >= from && n.start < to))
                out.emplace_back(t.name, static_cast<long long>(n.start), static_cast<long long>(n.duration), n.pitch, n.velocity);
    std::sort(out.begin(), out.end());
    return out;
}

std::string patch(const std::string& rev, const std::string& ops) { return R"({"mgl_patch":1,"base_revision":")" + rev + R"(","ops":[)" + ops + "]}"; }
Json stdioCall(mcp::McpServer& server, int id, const char* tool, Json arguments) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json(tool);
    params["arguments"] = std::move(arguments);
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(id);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    auto r = server.handle(msg);
    return r ? *r : Json::object();
}
std::string stdioText(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    const auto& c = r["result"]["content"];
    return c.isArray() && !c.asArray().empty() ? c.asArray()[0]["text"].asString() : std::string();
}
bool hex64(const std::string& s) { return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos; }
}  // namespace

class TestMcpCandidateRecord : public QObject {
    Q_OBJECT
private slots:
    void recordFields() {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        const auto o = f.open("duo.mgl");
        Json t = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
        Json c = t;
        c["transaction"] = Json(patch(o.revision, R"({"op":"adjust_track","track":"BASS","transpose":2})"));
        auto made = f.call("candidate.create", c);
        QVERIFY2(!made.isError, made.text.c_str());
        const Json& rec = made.structured["record"];
        QVERIFY2(rec.isObject(), made.structured.dump().c_str());
        QVERIFY(hex64(rec["id"].asString()));
        QCOMPARE(rec["tool"].asString(), std::string("transaction"));
        QCOMPARE(rec["base_token"].asString(), o.revision);
        QVERIFY(hex64(rec["base_hash"].asString()) && hex64(rec["result_hash"].asString()));
        QVERIFY(rec["base_hash"].asString() != rec["result_hash"].asString());
        QVERIFY(rec["parent_ids"].asArray().empty());
        QVERIFY(!rec["added"].asArray().empty() && !rec["removed"].asArray().empty());  // transposed notes: new values
        QVERIFY(!rec["approval"]["approved"].asBool(true));
        // the record id is the MG-3578 record hash of the stored record
        const mcp::Candidate& stored = f.ws()->session(o.session)->candidates.at(made.structured["candidate_id"].asString());
        QCOMPARE(edit::recordHash(stored.record), rec["id"].asString());
        QCOMPARE(stored.record.resultHash, edit::canonicalEventHash(stored.project.score));

        // a chained candidate names its parent's record
        Json c2 = t;
        c2["from_candidate_id"] = made.structured["candidate_id"];
        c2["transaction"] = Json(patch(made.structured["revision"].asString(), R"({"op":"adjust_track","track":"LEAD","velocity_offset":4})"));
        auto chained = f.call("candidate.create", c2);
        QVERIFY2(!chained.isError, chained.text.c_str());
        QCOMPARE(chained.structured["record"]["parent_ids"].asArray().size(), std::size_t{1});
        QCOMPARE(chained.structured["record"]["parent_ids"].asArray()[0].asString(), rec["id"].asString());
        QCOMPARE(chained.structured["record"]["base_hash"].asString(), rec["result_hash"].asString());

        // list returns the same records
        auto listed = f.call("candidate.list", args({{"session_id", Json(o.session)}}));
        QVERIFY2(!listed.isError, listed.text.c_str());
        QCOMPARE(listed.structured["candidates"].asArray().size(), std::size_t{2});
        for (const auto& e : listed.structured["candidates"].asArray()) QVERIFY(hex64(e["record"]["id"].asString()));

        // discard: unchanged arguments, the project itself never changes
        auto gone = f.call("candidate.discard", args({{"session_id", Json(o.session)}, {"candidate_id", chained.structured["candidate_id"]}}));
        QVERIFY2(!gone.isError && gone.structured["discarded"].asBool(false), gone.text.c_str());
        QCOMPARE(f.ws()->session(o.session)->open.at(o.project).revision, o.revision);
    }

    void toolsUnchanged() {
        const auto reg = mcp::builtinRegistry();
        for (const char* n : {"candidate.create", "candidate.list", "candidate.discard"}) QVERIFY2(reg.find(n), n);
        const auto* create = reg.find("candidate.create");
        const auto& props = create->inputSchema["properties"].asObject();
        QCOMPARE(props.size(), std::size_t{4});  // session_id, project_id, transaction, from_candidate_id
        for (const char* k : {"session_id", "project_id", "transaction", "from_candidate_id"}) QVERIFY2(props.count(k), k);
    }

    // T019 (FR-008): merge and promote stay the person's.
    void aiCallersCannotMergeOrPromote() {
        Json a = Json::object();
        a["from"] = Json("idea");
        a["into"] = Json("main");
        {
            mcp::ToolRegistry reg;
            mcp::registerSongWorkspaceTools(reg);
            mcp::registerSongMergeTools(reg);
            mcp::ToolContext ai;
            ai.aiRole = true;
            for (const char* tool : {"song.merge", "song.promote"}) {
                auto r = reg.call(tool, a, ai);
                QVERIFY2(r && r->isError && r->text.find("mcp.tool.host_control_closed") != std::string::npos, tool);
                mcp::ToolContext person;  // the person's own call reaches the tool (it then needs its song and grant)
                auto p = reg.call(tool, a, person);
                QVERIFY2(p && p->text.find("mcp.tool.host_control_closed") == std::string::npos, tool);
            }
        }
        const auto server = [](bool grant) {
            mcp::ToolRegistry r;
            mcp::registerSongWorkspaceTools(r);
            mcp::registerSongMergeTools(r);
            mcp::ServerOptions o;
            (void)o.permissions.grant("project.mutate");
            if (grant) o.songMergeTarget = std::string("main");  // --grant-merge main
            return std::make_unique<mcp::McpServer>(std::move(r), std::move(o));
        };
        auto closed = server(false);
        for (const char* tool : {"song.merge", "song.promote"})
            QVERIFY2(stdioText(stdioCall(*closed, 3, tool, a)).find("mcp.tool.host_control_closed") != std::string::npos, tool);
        auto granted = server(true);
        QVERIFY(stdioText(stdioCall(*granted, 4, "song.merge", a)).find("mcp.tool.host_control_closed") == std::string::npos);
        // no new tool: the candidate tools are still exactly create, list and discard
        const auto reg = mcp::builtinRegistry();
        std::vector<std::string> candidateTools;
        for (const auto* spec : reg.tools())
            if (spec->name.rfind("candidate.", 0) == 0) candidateTools.push_back(spec->name);
        std::sort(candidateTools.begin(), candidateTools.end());
        QCOMPARE(candidateTools, (std::vector<std::string>{"candidate.create", "candidate.discard", "candidate.list"}));
    }

    void oneCellMotifEditClonesTheme() {  // T015
        mgtest::McpWorkspaceFixture f({{"shared.mgl", kShared}});
        const auto o = f.open("shared.mgl");
        const Composition before = f.ws()->session(o.session)->open.at(o.project).project.score;
        Json m = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                       {"theme", Json("HOOK")}, {"track", Json("LEAD")}, {"section", Json("B")}});
        JsonArray motif, rhythm;
        for (const char* p : {"D4", "F4", "A4", "F4"}) motif.push_back(Json(p));
        for (int i = 0; i < 4; ++i) rhythm.push_back(Json("1/4"));
        m["motif"] = Json(motif);
        m["rhythm"] = Json(rhythm);
        auto made = f.call("melody.apply_motif", m);
        QVERIFY2(!made.isError, made.text.c_str());
        QCOMPARE(made.structured["theme_clone"].asString(), std::string("HOOK_LEAD_B"));
        QCOMPARE(made.structured["note"].asString(), std::string("theme cloned for LEAD/B"));
        QVERIFY(made.structured["notes_added"].asInt() + made.structured["notes_modified"].asInt() > 0);
        const mcp::Candidate& cand = f.ws()->session(o.session)->candidates.at(made.structured["candidate_id"].asString());
        // SC-004: no note outside LEAD's section B (bars 5-8 at 4/4, PPQ 480) changed; the open project is unchanged
        const long long b0 = 4LL * 1920, b1 = 8LL * 1920;
        QVERIFY(notesOutside(cand.project.score, "LEAD", b0, b1) == notesOutside(before, "LEAD", b0, b1));
        QVERIFY(notesOutside(cand.project.score, "", 0, 0) != notesOutside(before, "", 0, 0));
        QCOMPARE(f.ws()->session(o.session)->open.at(o.project).revision, o.revision);
        QVERIFY(notesOutside(f.ws()->session(o.session)->open.at(o.project).project.score, "", 0, 0) == notesOutside(before, "", 0, 0));

        // through a phrase: refused, nothing staged
        const std::size_t kept = f.ws()->session(o.session)->candidates.size();
        m["track"] = Json("ECHO");
        auto refused = f.call("melody.apply_motif", m);
        QVERIFY(refused.isError);
        QVERIFY2(refused.text.find("mgl.clone.via_phrase") != std::string::npos, refused.text.c_str());
        QCOMPARE(f.ws()->session(o.session)->candidates.size(), kept);
        // track without section is a usage refusal
        m.mutObject().erase("section");
        m["track"] = Json("LEAD");
        auto half = f.call("melody.apply_motif", m);
        QVERIFY(half.isError && half.text.find("mcp.melody.cell") != std::string::npos);
    }

    // SC-001 (T007): every generate-class tool keeps nothing or a session candidate only; none keeps the song or a file,
    // so a generated result reaches the song only through the person's apply in the studio (CandidateFlow).
    void generateToolsKeepCandidatesOnly() {
        const auto reg = mcp::builtinRegistry();
        int generate = 0;
        for (const auto* spec : reg.tools()) {
            const auto w = mcp::writeClassOf(*spec);
            if (!w.generateClass) continue;
            ++generate;
            QVERIFY2(w.keeps == mcp::Keeps::Nothing || w.keeps == mcp::Keeps::CandidateOnly, spec->name.c_str());
            QVERIFY2(!w.hostControl, spec->name.c_str());
        }
        QVERIFY(generate > 0);
    }
};

MG_QTEST_GUILESS_MAIN(test_mcp_candidate_record, TestMcpCandidateRecord)
#include "test_mcp_candidate_record.moc"
