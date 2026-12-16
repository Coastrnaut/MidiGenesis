// MG-3579: one named case per refusal of the protected-write rules (steer d40c4f92a section 1): direct writes, stale
// variants, altered hashes, shared motifs, crossing notes, CC and bend leaks, disconnect, autonomous resume, and the
// run-time refusals in the tool dispatch. Calls only the product functions of MG-3575..3579. Written for the pinned gate after MG-3570..3584; not run before it (BUILD-1000).
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <limits>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/scoped_write.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mcp/write_class.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/theme_isolation.h"
#include "midigenesis/mgl/transaction.h"

namespace {
const char* g_case = "";
}

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed in %s: %s (%s:%d)\n", g_case, #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "%s: unexpected success\n", g_case); else if (res_.error().code != (c)) std::fprintf(stderr, "%s: code %s: %s\n", g_case, res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

// MG-3579 F2: reserve, then confirm as after a successful commit.
Result<Composition> approveNow(edit::CandidateStore& s, const std::string& id, const Composition& cur, const std::string& tok,
                               const std::string& who, const std::string& label) {
    auto r = s.reserve(id, cur, tok, who, label);
    if (r) (void)s.confirm(id);
    return r;
}

Composition song() {
    Composition c;
    c.title = "protected writes";
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch;
        ch.start = b * kBar; ch.duration = kBar; ch.symbol = "C"; ch.roman = "I"; ch.root = 0; ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1;
    for (int beat = 0; beat < 32; ++beat) {
        Note n; n.id = c.allocateId(); n.start = beat * 480; n.duration = 400; n.pitch = 64 + beat % 5; n.velocity = 90;
        lead.notes.push_back(n);
    }
    for (int b = 0; b < 8; ++b) {
        Note m; m.id = c.allocateId(); m.start = b * kBar; m.duration = 960; m.pitch = 36; m.velocity = 100;
        bass.notes.push_back(m);
    }
    c.tracks = {lead, bass};
    return c;
}

// The lead's notes in bar 2 moved up `semitones`.
Composition raised(const Composition& base, int semitones) {
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= kBar && n.start < 2 * kBar) n.pitch += semitones;
    return r;
}

edit::RegenScope bar2(const Composition& c) {
    edit::RegenScope s;
    s.tracks = {c.tracks[0].id};
    s.begin = kBar;
    s.end = 2 * kBar;
    return s;
}

edit::CandidateDetails details(std::uint64_t seed) {
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.toolVersion = 1;
    d.seed = seed;
    return d;
}

bool has(const std::vector<Note>& v, const Note& n) { return std::find(v.begin(), v.end(), n) != v.end(); }

mcp::ToolSpec planted(const std::string& name, mcp::SideEffect effect, std::vector<std::string> caps) {
    mcp::ToolSpec s;
    s.name = name;
    s.title = "Planted";
    s.description = "Planted tool for the refusal suite";
    s.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
    s.outputSchema = Json::parse(R"({"type":"object"})").value();
    s.capabilities = std::move(caps);
    s.sideEffect = effect;
    s.handler = [](const Json&, mcp::ToolContext&) { return mcp::ToolOutcome{Json::object(), false, {}}; };
    return s;
}

int directWrites() {
    g_case = "direct_writes";
    const Composition base = song();
    const std::string before = edit::canonicalEventHash(base);
    Composition outside = raised(base, 2);
    outside.tracks[0].notes[0].pitch += 1;  // bar 1: outside the scope
    CHECK(CODE(edit::checkScopedResult(base, outside, bar2(base)), "regen.outside_scope"));
    Composition otherTrack = raised(base, 2);
    otherTrack.tracks[1].notes[1].velocity = 20;  // a bass note: another track
    CHECK(CODE(edit::checkScopedResult(base, otherTrack, bar2(base)), "regen.outside_scope"));
    CHECK(CODE(edit::makeScopedProposal(base, "t", outside, bar2(base)), "regen.outside_scope"));
    CHECK(edit::checkScopedResult(base, raised(base, 2), bar2(base)).ok());  // the scoped change itself is fine
    CHECK(edit::canonicalEventHash(base) == before);

    mcp::ToolRegistry bad;
    CHECK(bad.add(planted("generator.apply", mcp::SideEffect::ProjectMutation, {"project.mutate"})).ok());
    const auto r = mcp::checkWriteClasses(bad);
    CHECK(!r.ok());
    CHECK(std::find(r.generateThatKeepSong.begin(), r.generateThatKeepSong.end(), "generator.apply") !=
          r.generateThatKeepSong.end());
    return 0;
}

int staleVariants() {
    g_case = "stale_variants";
    const Composition base = song();
    const std::string token = "rev-1";
    auto p = edit::adoptVariant(base, token, raised(base, 4));
    CHECK(p.ok());
    edit::CandidateStore store;
    auto id = store.keep(p.value(), details(1));
    CHECK(id.ok());
    Composition handEdited = base;
    handEdited.tracks[0].notes[0].velocity = 33;
    const std::string edited = edit::canonicalEventHash(handEdited);
    CHECK(CODE(approveNow(store, id.value(), handEdited, "rev-2", "person", "Use variant"), "candidate.stale"));
    CHECK(CODE(approveNow(store, id.value(), handEdited, token, "person", "Use variant"), "candidate.stale"));
    CHECK(edit::canonicalEventHash(handEdited) == edited);
    CHECK(!store.find(id.value())->approval.approved);

    Composition stranger = song();
    stranger.tracks[0].id += 100;  // other track ids: another song
    CHECK(CODE(edit::adoptVariant(base, token, stranger), "variant.other_song"));
    CHECK(CODE(edit::adoptVariant(base, token, base), "variant.unchanged"));
    return 0;
}

int alteredHashes() {
    g_case = "altered_hashes";
    const Composition base = song();
    const std::string token = "rev-1";
    auto p = edit::makeScopedProposal(base, token, raised(base, 2), bar2(base));
    CHECK(p.ok());
    edit::CandidateStore origin;
    auto id = origin.keep(p.value(), details(5));
    CHECK(id.ok());
    const edit::CandidateRecord rec = *origin.find(id.value());

    edit::CandidateStore swapped;
    CHECK(swapped.adopt(rec, base, raised(base, 9)).ok());  // result no longer matches the record
    CHECK(CODE(approveNow(swapped, rec.id, base, token, "person", "load"), "candidate.altered"));
    edit::CandidateRecord forged = rec;
    forged.details.tool = "song.promote";  // id no longer matches the record text
    edit::CandidateStore forgedStore;
    CHECK(forgedStore.adopt(forged, base, raised(base, 2)).ok());
    CHECK(CODE(approveNow(forgedStore, forged.id, base, token, "person", "load"), "candidate.altered"));
    CHECK(!swapped.find(rec.id)->approval.approved && !forgedStore.find(forged.id)->approval.approved);
    return 0;
}

const char* kPlan = R"MGL(MGL 1
COMPOSITION "Shared motif"
KEY C_MAJOR
TEMPO 120
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK PAD { ROLE PAD; THEME HOOK }
)MGL";

using Ev = std::tuple<Tick, int, Tick, int>;
std::vector<Ev> events(const Composition& c, const std::string& track, Tick from, Tick to) {
    std::vector<Ev> out;
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= from && n.start < to) out.emplace_back(n.start, n.pitch, n.duration, n.velocity);
    std::stable_sort(out.begin(), out.end());
    return out;
}

int sharedMotifs() {
    g_case = "shared_motifs";
    auto parsed = mgl::parseText(kPlan);
    CHECK(parsed.ok());
    const mgl::Document& plan = *parsed.document;
    auto cl = mgl::cloneThemeForCell(plan, "HOOK", "LEAD", "B");
    CHECK(cl.ok());
    mgl::CompileOptions o;
    o.seed = 3;
    auto compiled = mgl::compile(cl->plan, o);
    CHECK(compiled.ok());
    const Composition c1 = *compiled.composition;
    Tick b0 = -1;
    for (const auto& s : c1.sections) {
        std::string l = s.label;
        for (auto& ch : l) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        if (l == "b") b0 = c1.timeMap.barToTick(s.startBar);
    }
    CHECK(b0 > 0);
    mgl::Project project{cl->plan, c1};
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::ReplaceMotif;
    op.theme = cl->name;
    op.motif = {"B4", "A4", "G4", "F4"};
    for (int i = 0; i < 4; ++i) op.rhythm.push_back(mgl::Duration::parse("1/4").value());
    auto receipt = mgl::applyTransaction(project, mgl::Transaction{mgl::revisionOf(project), {op}});
    CHECK(receipt.ok);
    const Tick end = std::numeric_limits<Tick>::max();
    CHECK(events(project.score, "LEAD", b0, end) != events(c1, "LEAD", b0, end));  // the edited cell changed
    CHECK(events(project.score, "LEAD", 0, b0) == events(c1, "LEAD", 0, b0));      // LEAD in A kept
    CHECK(events(project.score, "PAD", 0, end) == events(c1, "PAD", 0, end));      // every PAD cell kept
    // Editing the shared theme itself, without a clone, would change PAD: the clone is what isolates.
    CHECK(mgl::themeConsumers(project.plan, "HOOK").size() == 3);
    return 0;
}

int crossingNotes() {
    g_case = "crossing_notes";
    Composition base = song();
    base.tracks[0].notes[9].duration = 900;  // starts at 4320, sounds into the selection from 4800
    const std::string before = edit::canonicalEventHash(base);
    const Tick a = 2 * kBar + 960, b = 3 * kBar;
    std::optional<edit::SelectionProposal> got;
    for (std::uint64_t seed = 1; seed <= 32 && !got; ++seed) {
        auto p = edit::proposeSelectionRegeneration(base, "rev-1", base.tracks[0].id, a, b, seed);
        if (p) got = p.value();
        else CHECK(p.error().code == "regen.unchanged");
    }
    CHECK(got.has_value());
    CHECK(has(got->proposal.result.tracks[0].notes, base.tracks[0].notes[9]));
    CHECK(edit::canonicalEventHash(base) == before);
    // Cutting the crossing note short is a change outside the selection: refused.
    Composition cut = base;
    cut.tracks[0].notes[9].duration = 400;
    edit::RegenScope sel;
    sel.tracks = {base.tracks[0].id};
    sel.begin = a;
    sel.end = b;
    CHECK(CODE(edit::checkScopedResult(base, cut, sel), "regen.outside_scope"));
    return 0;
}

int ccBendLeaks() {
    g_case = "cc_bend_leaks";
    const Composition base = song();
    Composition cc = raised(base, 2);
    ControlEvent mod; mod.tick = kBar; mod.type = ControlType::ControlChange; mod.a = 1; mod.b = 64;
    cc.tracks[1].controls.push_back(mod);  // the bass: another track
    CHECK(CODE(edit::checkScopedResult(base, cc, bar2(base)), "regen.outside_scope"));
    Composition bend = raised(base, 2);
    ControlEvent pb; pb.tick = kBar + 480; pb.type = ControlType::PitchBend; pb.b = 4096;
    bend.tracks[0].controls.push_back(pb);  // the scope track, inside the bars: still not a note
    CHECK(CODE(edit::checkScopedResult(base, bend, bar2(base)), "regen.outside_scope"));
    CHECK(CODE(edit::makeScopedProposal(base, "t", bend, bar2(base)), "regen.outside_scope"));
    return 0;
}

int disconnect() {
    g_case = "disconnect";
    const Composition base = song();
    const std::string token = "rev-1";
    const std::string before = edit::canonicalEventHash(base);
    edit::CandidateRecord rec;
    {
        auto p = edit::makeScopedProposal(base, token, raised(base, 2), bar2(base));
        CHECK(p.ok());
        edit::CandidateStore aiTurn;  // the AI's turn ends here, nobody approved
        auto id = aiTurn.keep(p.value(), details(8));
        CHECK(id.ok());
        rec = *aiTurn.find(id.value());
        CHECK(!rec.approval.approved);
    }
    CHECK(edit::canonicalEventHash(base) == before);  // nothing reached the song
    Composition moved = base;
    moved.tracks[1].notes[0].velocity = 50;  // the person kept working
    edit::CandidateStore reopened;
    CHECK(reopened.adopt(rec, base, raised(base, 2)).ok());
    CHECK(!reopened.find(rec.id)->approval.approved);
    CHECK(CODE(approveNow(reopened, rec.id, moved, "rev-2", "person", "late"), "candidate.stale"));
    CHECK(!reopened.find(rec.id)->approval.approved);
    return 0;
}

int autonomousResume() {
    g_case = "autonomous_resume";
    const Composition base = song();
    const std::string token = "rev-1";
    auto p = edit::makeScopedProposal(base, token, raised(base, 2), bar2(base));
    CHECK(p.ok());
    edit::CandidateStore store;
    auto id = store.keep(p.value(), details(9));
    CHECK(id.ok());
    auto applied = approveNow(store, id.value(), base, token, "person", "apply");
    CHECK(applied.ok());
    CHECK(CODE(approveNow(store, id.value(), base, token, "resumed run", "apply again"), "candidate.applied"));
    auto back = store.undo(id.value(), applied.value());
    CHECK(back.ok());
    // The undo is a new revision of the song: a resumed run holding the old token is stale, even on the same notes.
    CHECK(CODE(approveNow(store, id.value(), back.value(), "rev-3", "resumed run", "after undo"), "candidate.stale"));
    // A run that resumes while the person's commit is still in flight cannot take the same candidate.
    auto held = store.reserve(id.value(), back.value(), token, "person", "again");
    CHECK(held.ok());
    CHECK(CODE(store.reserve(id.value(), back.value(), token, "resumed run", "too"), "candidate.reserved"));
    CHECK(store.release(id.value()).ok());

    auto q = edit::makeScopedProposal(base, token, raised(base, 5), bar2(base));
    CHECK(q.ok());
    edit::CandidateStore staged;
    auto sid = staged.keep(q.value(), details(10));
    CHECK(sid.ok());
    CHECK(CODE(approveNow(staged, sid.value(), applied.value(), "rev-2", "resumed run", "stale"), "candidate.stale"));
    return 0;
}


// The tool dispatch refuses at run time, before the handler runs: a generate tool declared as a song write, and a host
// control called from an AI role's tool loop. The same host control still runs for the person.
int runtimeDispatch() {
    g_case = "runtime_dispatch";
    int ran = 0;
    const auto counted = [&ran](mcp::ToolSpec s) {
        s.handler = [&ran](const Json&, mcp::ToolContext&) { ++ran; return mcp::ToolOutcome{Json::object(), false, {}}; };
        return s;
    };
    const auto refusedWith = [](const std::optional<mcp::ToolOutcome>& out, const char* code) {
        return out && out->isError && out->text.find(code) != std::string::npos;
    };
    mcp::ToolRegistry reg;
    CHECK(reg.add(counted(planted("generator.apply", mcp::SideEffect::ProjectMutation, {"project.mutate"}))).ok());
    CHECK(reg.add(counted(planted("harmony.apply", mcp::SideEffect::CandidateWrite, {"candidate.write"}))).ok());
    CHECK(reg.add(counted(planted("song.merge", mcp::SideEffect::ProjectMutation, {"project.mutate"}))).ok());
    const Json args = Json::object();

    mcp::ToolContext person;
    CHECK(refusedWith(reg.call("generator.apply", args, person), "mcp.tool.generate_writes_song"));
    CHECK(ran == 0);
    mcp::ToolContext ai;
    ai.aiRole = true;
    CHECK(refusedWith(reg.call("generator.apply", args, ai), "mcp.tool.generate_writes_song"));
    CHECK(ran == 0);
    auto staged = reg.call("harmony.apply", args, ai);  // staging a candidate is allowed
    CHECK(staged && !staged->isError && ran == 1);
    CHECK(refusedWith(reg.call("song.merge", args, ai), "mcp.tool.host_control_closed"));
    CHECK(ran == 1);
    auto merged = reg.call("song.merge", args, person);  // the person keeps the control
    CHECK(merged && !merged->isError && ran == 2);
    return 0;
}

// F4: a locked note of the song that the variant carries under another id is matched by content and kept, and the rest
// of the variant is adopted instead of the whole adoption failing.
int lockedVariantNotes() {
    g_case = "locked_variant_notes";
    Composition base = song();
    base.tracks[0].notes[5].locked = true;  // 2400, inside bar 2
    Composition variant = raised(base, 2);
    variant.tracks[0].notes[5] = base.tracks[0].notes[5];
    variant.tracks[0].notes[5].id += 500;  // the variant's copy has its own ids
    variant.tracks[0].notes[5].locked = false;
    auto p = edit::adoptVariant(base, "rev-1", variant);
    if (!p.ok()) std::fprintf(stderr, "%s: %s\n", g_case, p.error().message.c_str());
    CHECK(p.ok());
    const auto& notes = p.value().result.tracks[0].notes;
    CHECK(has(notes, base.tracks[0].notes[5]));  // the song's locked note, with its own id
    CHECK(std::count_if(notes.begin(), notes.end(), [](const Note& n) { return n.start == 2400; }) == 1);
    CHECK(has(notes, base.tracks[0].notes[0]));  // bar 1 unchanged
    int raisedNotes = 0;
    for (const auto& n : notes)
        if (n.start >= kBar && n.start < 2 * kBar && !n.locked) ++raisedNotes;
    CHECK(raisedNotes == 3);
    // Only the locked note differs (by id): nothing to adopt.
    Composition onlyLocked = base;
    onlyLocked.tracks[0].notes[5].id += 500;
    onlyLocked.tracks[0].notes[5].locked = false;
    CHECK(CODE(edit::adoptVariant(base, "rev-1", onlyLocked), "variant.unchanged"));
    return 0;
}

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
bool stdioError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string stdioText(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    const auto& c = r["result"]["content"];
    return c.isArray() && !c.asArray().empty() ? c.asArray()[0]["text"].asString() : std::string();
}

// F1: the stdio MCP client is an AI. Session tools stay open; merge and promote are closed unless the person started the
// server with --grant-merge (songMergeTarget), and then they reach the tool.
int stdioHostControls() {
    g_case = "stdio_host_controls";
    mcp::WorkspaceConfig cfg;
    // Only sessions are opened: nothing is listed or written. The root is still a folder of this test's own, removed
    // at the end, rather than the whole temporary folder.
    const mgtest::ScopedTempDir root("mg_protect_writes_stdio_");
    CHECK(root.ok());
    cfg.roots = {root.path()};
    auto sessions = mcp::WorkspaceSessions::create(cfg);
    CHECK(sessions.ok());
    {
        mcp::ServerOptions o;
        o.workspace = sessions.value().get();
        mcp::McpServer server(mcp::builtinRegistry(), std::move(o));
        Json opened = stdioCall(server, 1, "workspace.open_session", Json::object());
        if (stdioError(opened)) std::fprintf(stderr, "%s: %s\n", g_case, stdioText(opened).c_str());
        CHECK(!stdioError(opened));
        Json args = Json::object();
        args["session_id"] = opened["result"]["structuredContent"]["session_id"];
        if (!args["session_id"].isString()) {  // older result shape: the id is in the text block
            auto parsed = Json::parse(stdioText(opened));
            CHECK(parsed.ok());
            args["session_id"] = parsed.value()["session_id"];
        }
        Json closed = stdioCall(server, 2, "workspace.close_session", args);
        CHECK(!stdioError(closed));
    }
    for (const char* n : {"workspace.list_projects", "workspace.open_project", "workspace.open_session", "workspace.close_session",
                          "workspace.info", "workspace.quota", "edit.undo", "candidate.discard", "export.midi"})
        CHECK(!mcp::isHostControl(n));

    const auto mergeServer = [](bool target) {
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::registerSongMergeTools(r);
        mcp::ServerOptions o;
        (void)o.permissions.grant("project.mutate");
        if (target) o.songMergeTarget = std::string("main");
        return std::make_unique<mcp::McpServer>(std::move(r), std::move(o));
    };
    Json mergeArgs = Json::object();
    mergeArgs["from"] = Json("idea");
    mergeArgs["into"] = Json("main");
    auto closedServer = mergeServer(false);
    for (const char* tool : {"song.merge", "song.promote"}) {
        Json r = stdioCall(*closedServer, 3, tool, mergeArgs);
        CHECK(stdioError(r) && stdioText(r).find("mcp.tool.host_control_closed") != std::string::npos);
    }
    auto grantedServer = mergeServer(true);
    Json r = stdioCall(*grantedServer, 4, "song.merge", mergeArgs);
    CHECK(stdioText(r).find("mcp.tool.host_control_closed") == std::string::npos);  // the grant lets the call reach the tool
    return 0;
}

}  // namespace

MG_TEST_MAIN(protect_writes_refusal_core_check) {
    for (int (*c)() : {directWrites, staleVariants, alteredHashes, sharedMotifs, crossingNotes, ccBendLeaks, disconnect,
                       autonomousResume, runtimeDispatch, lockedVariantNotes, stdioHostControls})
        if (int r = c()) return r;
    std::printf("protect_writes_refusal_check: OK\n");
    return 0;
}
