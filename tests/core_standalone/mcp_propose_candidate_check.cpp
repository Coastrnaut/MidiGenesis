// MG-3953 (specs/3953-mg-3953-mcp-propose-session-candidate): a song refined over MCP is proposed by its candidate id.
// Drives the real McpServer as midigenesis_ws_mcp sets it up (every built-in tool, the song tools of the song server, sessions
// without folders) over an in-memory workspace, as an assistant would: list, open, refine and keep, propose, and the person
// approves. No score text is sent. Then the rules (stale, locked, no leave to propose), every wrong id with its own code and
// the unchanged calls by text. A drum fill made with rhythm.apply is proposed, promoted under --grant-merge main and undone by
// the person (MG-1492 FR-003). Each of the five planted servers must fail at its named step. No provider, no file, no network.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

// A failed step returns its name, so a planted server can be checked to fail at the step that must catch it.
#define STEP(name, x) do { if (!(x)) return std::string(name); } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

const char* kSong = R"(MGL 1
COMPOSITION "Paper lanterns"
TEMPO 112
KEY D_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | VI | III | VII }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

// MG-1492: the waltz of test_mcp_rhythm with a lead part.
const char* kFillSong = R"(MGL 1
COMPOSITION "Paper lanterns"
TEMPO 100
KEY C_MAJOR
METER 3/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY { C | F | G | C }
TRACK DRUMS { ROLE drums; ENGINE drums_four_on_floor }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

using Propose = std::function<mcp::ToolOutcome(const mcp::ToolHandler& real, const Json& args, mcp::ToolContext& ctx)>;

Json args(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json j = Json::object();
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

mcp::ToolRegistry songServerTools(mcp::ProposeInput input, const Propose& planted) {
    mcp::ToolRegistry real = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(real, input);
    if (!planted) return real;
    mcp::ToolRegistry out;
    for (const auto* t : real.tools()) {
        mcp::ToolSpec s = *t;
        if (s.name == "song.propose") s.handler = [planted, handler = t->handler](const Json& a, mcp::ToolContext& c) { return planted(handler, a, c); };
        if (auto st = out.add(std::move(s)); !st.ok()) throw std::runtime_error(st.error().message);
    }
    return out;
}

Track& lead(Composition& c) {
    for (auto& t : c.tracks)
        if (t.name == "LEAD") return t;
    throw std::runtime_error("the song has no LEAD part");
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;  // the studio side
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    int id = 1;

    // fillSong: the song of MG-1492 without a lock, on a server that the person also started with --grant-merge main.
    explicit Harness(const Propose& planted = {}, bool grant = true, mcp::ProposeInput input = mcp::ProposeInput::ScoreOrCandidate, bool fillSong = false) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        ws::CompileRequest plan;
        plan.source = fillSong ? kFillSong : kSong;
        plan.baseToken = person->token();
        if (auto r = ws::compilePlan(*person, plan); !r.ok()) throw std::runtime_error("compile: " + r.error().message);
        if (!fillSong) {
            Composition locked = person->head().envelope.score;
            lead(locked).notes.front().locked = true;  // the person locks one note
            if (auto r = person->edit(locked, "lock the first note"); !r.ok()) throw std::runtime_error("lock: " + r.error().message);
        }
        mcp::WorkspaceConfig config;
        config.offersSong = true;
        sessions = mcp::WorkspaceSessions::create(config).take();
        mcp::ServerOptions o;
        o.workspace = sessions.get();
        o.songWorkspace = &*svc;
        if (grant) (void)o.permissions.grantFromLaunch("candidate.write");
        auto tools = songServerTools(input, planted);
        if (fillSong) {
            mcp::registerSongMergeTools(tools);
            (void)o.permissions.grant("project.mutate");
            o.songMergeTarget = std::string("main");
        }
        server.emplace(std::move(tools), std::move(o));
    }
    Json call(const char* tool, Json arguments) {
        Json params = args({{"name", Json(tool)}, {"arguments", std::move(arguments)},
                            {"_meta", args({{mcp::kMetaProtocolVersion, Json(mcp::kModernRevision)}, {mcp::kMetaClientCapabilities, Json::object()}})}});
        return *server->handle(args({{"jsonrpc", Json("2.0")}, {"id", Json(id++)}, {"method", Json("tools/call")}, {"params", std::move(params)}}));
    }
    std::string token() { return svc->snapshot("main")->token.str(); }
    std::size_t branches() { return svc->branches().value().size(); }
    // The person changes the song in the studio (the last note of LEAD, which is not locked).
    bool personEdits() {
        Composition c = person->head().envelope.score;
        lead(c).notes.back().velocity = lead(c).notes.back().velocity == 70 ? 71 : 70;
        return person->edit(c, "edit in the studio").ok();
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}
bool refusedWith(const Json& r, const std::string& code) { return isError(r) && text(r).rfind(code + ":", 0) == 0; }
Json out(const Json& r) { return r["result"]["structuredContent"]; }

struct Opened {
    std::string session, project;
};

// An assistant's way to the song: a session, the listing, the entry with root_id song, open. Empty ids when a step fails.
Opened openSong(Harness& h) {
    Opened o;
    const Json s = h.call("workspace.open_session", Json::object());
    if (isError(s)) return o;
    o.session = out(s)["session_id"].asString();
    const Json l = h.call("workspace.list_projects", args({{"session_id", Json(o.session)}}));
    if (isError(l)) return o;
    std::string pid;
    int songs = 0;
    const Json listed = out(l)["projects"];
    for (const auto& p : listed.asArray())
        if (p["root_id"].asString() == "song" && p["name"].asString() == "song/Paper lanterns") {
            pid = p["project_id"].asString();
            ++songs;
        }
    if (songs != 1) return o;
    if (isError(h.call("workspace.open_project", args({{"session_id", Json(o.session)}, {"project_id", Json(pid)}})))) return o;
    o.project = pid;
    return o;
}

// The candidate an assistant keeps with evolve.refine_keep; empty when refused.
std::string refineAndKeep(Harness& h, const Opened& o) {
    const Json objectives(JsonArray{args({{"metric", Json("pitch.range_semitones")}, {"sense", Json("more")}}),
                                    args({{"metric", Json("texture.polyphony_mean")}, {"sense", Json("target")}, {"low", Json(0.2)}, {"high", Json(0.7)}})});
    for (int seed = 5; seed < 9; ++seed) {  // a run that finds no better state keeps nothing; the next seed is tried then
        const Json r = h.call("evolve.refine_keep",
                              args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"method", Json("hill_climb")}, {"objectives", objectives},
                                    {"iterations", Json(20)}, {"seed", Json(seed)}, {"track", Json(1)}, {"operators_version", Json(evo::kMutationCatalogVersion)}}));
        if (!isError(r)) return out(r)["candidate_id"].asString();
        std::fprintf(stderr, "refine_keep, seed %d: %s\n", seed, text(r).c_str());
    }
    return {};
}

// A candidate with the given change, stored as the tools store theirs.
std::string keep(Harness& h, const Opened& o, const std::function<void(Composition&)>& change) {
    mgl::Project p = h.sessions->session(o.session)->open.at(o.project).project;
    change(p.score);
    auto c = h.sessions->storeCandidate(o.session, o.project, std::move(p), "", "test", "{}");
    return c.ok() ? c.value()->id : std::string();
}
void softer(Composition& c) { lead(c).notes.back().velocity = 33; }

Json byId(const std::string& base, const std::string& session, const std::string& candidate) {
    return args({{"base_revision", Json(base)}, {"session_id", Json(session)}, {"candidate_id", Json(candidate)}, {"reason", Json("wider lead")}});
}
Json byText(const std::string& base, const Composition& c) {
    return args({{"base_revision", Json(base)}, {"score", Json(toJson(c).dump())}, {"reason", Json("wider lead")}});
}

std::string noteText(const Composition& c) {
    Json parts = Json::array();
    const Json all = toJson(c);
    for (const auto& t : all["tracks"].asArray()) parts.push(t["notes"]);
    return parts.dump();
}

// US1: the chain; the approved notes are those of the candidate and the stored content equals the same music sent as text.
std::string chain(const Propose& planted) {
    Harness h(planted);
    const Opened o = openSong(h);
    STEP("chain.open", !o.project.empty());
    const auto& opened = h.sessions->session(o.session)->open.at(o.project);
    STEP("chain.opened_song", noteText(opened.project.score) == noteText(h.person->head().envelope.score) && opened.songToken == h.token() &&
                                  lead(h.sessions->session(o.session)->open.at(o.project).project.score).notes.front().locked);
    const std::string cid = refineAndKeep(h, o);
    STEP("chain.keep", !cid.empty());
    const Composition kept = h.sessions->session(o.session)->candidates.at(cid).project.score;
    STEP("chain.changed", noteText(kept) != noteText(h.person->head().envelope.score));
    const std::string before = h.token();
    const std::size_t branches = h.branches();
    const Json p = h.call("song.propose", byId(before, o.session, cid));
    STEP("chain.propose", !isError(p));
    STEP("chain.main_unchanged", h.token() == before && h.branches() == branches + 1);
    auto stored = h.svc->snapshotAt(out(p)["candidate_revision"].asString());
    STEP("chain.stored_draft", stored.ok() && stored->branch.kind == ws::BranchKind::Draft && stored->revision.author == "agent:assistant");
    STEP("chain.stored_notes", noteText(stored->envelope.score) == noteText(kept));
    const Json t = h.call("song.propose", byText(before, kept));
    STEP("chain.same_hash_as_text", !isError(t) && out(t)["candidate_hash"].asString() == out(p)["candidate_hash"].asString());
    auto rev = ws::RevisionId::parse(out(p)["candidate_revision"].asString());
    STEP("chain.approve", rev.ok() && ws::acceptStoredCandidate(*h.person, rev.value(), out(p)["candidate_hash"].asString(),
                                                                out(p)["base_revision"].asString(), "approve assistant").ok());
    STEP("chain.approved_notes", noteText(h.svc->snapshot("main")->envelope.score) == noteText(kept));
    // The listing now offers the approved song; the candidate of the old one is stale.
    const Json l = h.call("workspace.list_projects", args({{"session_id", Json(o.session)}}));
    const Json listed = out(l)["projects"];
    bool newer = false;
    for (const auto& e : listed.asArray()) newer = newer || (e["root_id"].asString() == "song" && e["project_id"].asString() != o.project);
    STEP("chain.lists_new_revision", newer);
    return {};
}

// US2: stale, locked and without leave; main and the branches stay.
std::string rules(const Propose& planted) {
    Harness h(planted);
    const Opened o = openSong(h);
    STEP("rules.open", !o.project.empty());
    const std::string cid = keep(h, o, softer);
    const std::string lockedId = keep(h, o, [](Composition& c) {
        lead(c).notes.front().pitch += 1;
        softer(c);
    });
    Composition head = h.person->head().envelope.score;
    const std::string lockedNote = std::to_string(lead(head).notes.front().id);
    STEP("rules.keep", !cid.empty() && !lockedId.empty());
    const std::string first = h.token();
    const std::size_t branches = h.branches();
    const Json locked = h.call("song.propose", byId(first, o.session, lockedId));
    STEP("rules.locked", refusedWith(locked, "ws.service.locked") && text(locked).find("note:" + lockedNote) != std::string::npos);
    STEP("rules.edit", h.personEdits());
    const std::string second = h.token();
    const Json oldBase = h.call("song.propose", byId(first, o.session, cid));
    STEP("rules.stale_old_base", refusedWith(oldBase, "ws.service.stale"));
    const Json newBase = h.call("song.propose", byId(second, o.session, cid));
    STEP("rules.stale_new_base", refusedWith(newBase, "ws.service.stale") && text(newBase).find(first) != std::string::npos &&
                                     text(newBase).find(second) != std::string::npos);
    STEP("rules.nothing_stored", h.branches() == branches && h.token() == second);
    h.store.setReadOnly(true);
    STEP("rules.read_only", refusedWith(h.call("song.propose", byId(second, o.session, cid)), "ws.service.read_only"));

    Harness closed(planted, false);  // the person did not allow proposals
    const Opened c = openSong(closed);
    STEP("rules.open_without_leave", !c.project.empty());
    const std::string id = keep(closed, c, softer);
    const std::size_t closedBranches = closed.branches();
    const Json denied = closed.call("song.propose", byId(closed.token(), c.session, id));
    STEP("rules.no_leave", isError(denied) && text(denied).find("mcp.permission.denied") != std::string::npos && closed.branches() == closedBranches);
    return {};
}

// US3: one code per cause, nothing stored.
std::string ids(const Propose& planted) {
    Harness h(planted);
    const Opened o = openSong(h), other = openSong(h);
    STEP("ids.open", !o.project.empty() && !other.project.empty());
    const std::string good = keep(h, o, softer), gone = keep(h, o, softer), undone = keep(h, o, softer), foreign = keep(h, other, softer);
    STEP("ids.keep", !good.empty() && !gone.empty() && !undone.empty() && !foreign.empty());
    const std::string base = h.token();
    const std::size_t branches = h.branches();
    STEP("ids.discard", !isError(h.call("candidate.discard", args({{"session_id", Json(o.session)}, {"candidate_id", Json(gone)}}))));
    const std::string revision = h.sessions->session(o.session)->candidates.at(undone).revision;
    STEP("ids.undo", !isError(h.call("edit.undo", args({{"session_id", Json(o.session)}, {"candidate_id", Json(undone)}, {"expected_revision", Json(revision)}}))));
    // Other music: a project of the session that is not the song of the workspace.
    auto own = h.sessions->createSessionProject(o.session, "Other tune");
    STEP("ids.other_music_project", own.ok());
    auto tune = h.sessions->storeCandidate(o.session, own.value()->id, h.sessions->session(o.session)->open.at(o.project).project, "", "test", "{}");
    STEP("ids.other_music_kept", tune.ok());

    const auto propose = [&](const std::string& session, const std::string& candidate) { return h.call("song.propose", byId(base, session, candidate)); };
    STEP("ids.unknown", refusedWith(propose(o.session, "c_" + std::string(32, '0')), "mcp.workspace.unknown_candidate"));
    STEP("ids.unknown_session", refusedWith(propose("s_" + std::string(32, '0'), good), "mcp.workspace.unknown_session"));
    STEP("ids.discarded", refusedWith(propose(o.session, gone), "mcp.song.candidate_discarded"));
    STEP("ids.undone", refusedWith(propose(o.session, undone), "mcp.song.candidate_discarded"));
    STEP("ids.other_session", refusedWith(propose(o.session, foreign), "mcp.song.candidate_other_session"));
    STEP("ids.other_music", refusedWith(propose(o.session, tune.value()->id), "mcp.song.candidate_not_from_song"));
    Json both = byId(base, o.session, good);
    Composition asText = h.person->head().envelope.score;
    softer(asText);
    both["score"] = Json(toJson(asText).dump());
    STEP("ids.both", refusedWith(h.call("song.propose", both), "mcp.song.propose_input"));
    STEP("ids.neither", refusedWith(h.call("song.propose", args({{"base_revision", Json(base)}})), "mcp.song.propose_input"));
    STEP("ids.session_only", refusedWith(h.call("song.propose", args({{"base_revision", Json(base)}, {"session_id", Json(o.session)}})), "mcp.song.propose_input"));
    STEP("ids.candidate_only", refusedWith(h.call("song.propose", args({{"base_revision", Json(base)}, {"candidate_id", Json(good)}})), "mcp.song.propose_input"));
    STEP("ids.nothing_stored", h.branches() == branches && h.token() == base);
    STEP("ids.good_still_works", !isError(propose(o.session, good)) && h.branches() == branches + 1);
    // The memory of discarded ids is bounded: the oldest is forgotten first.
    for (std::size_t i = 0; i < mcp::kMaxDiscardedIds; ++i) {
        const std::string c = keep(h, o, softer);
        STEP("ids.fill", h.sessions->discardCandidate(o.session, c).ok());
    }
    STEP("ids.oldest_forgotten", h.sessions->session(o.session)->discarded.size() == mcp::kMaxDiscardedIds &&
                                     refusedWith(propose(o.session, gone), "mcp.workspace.unknown_candidate"));
    return {};
}

// US4: a call by text gives the same answer in both forms, and the roles inside the studio see the entry of before.
std::string byTextAsBefore() {
    Harness before({}, true, mcp::ProposeInput::ScoreOnly), now;
    STEP("text.same_song", before.token() == now.token());
    const std::string base = now.token();
    Composition changed = now.person->head().envelope.score, locked = changed, broken = changed;
    softer(changed);
    lead(locked).notes.front().pitch += 1;
    lead(broken).notes[1].id = lead(broken).notes[0].id;
    Json notJson = byText(base, changed);
    notJson["score"] = Json("not a score");
    Json extra = byText(base, changed);
    extra["branch"] = Json("main");
    const std::string old = "w1-1-" + std::string(64, '0');
    for (const Json& a : {byText(old, changed), byText(base, locked), byText(base, broken), notJson, extra}) {
        const Json x = before.call("song.propose", a), y = now.call("song.propose", a);
        STEP("text.same_refusal", isError(x) && isError(y) && text(x) == text(y));
    }
    const Json x = before.call("song.propose", byText(base, changed)), y = now.call("song.propose", byText(base, changed));
    STEP("text.same_answer", !isError(x) && !isError(y));
    for (const char* k : {"candidate_branch", "candidate_hash", "base_revision", "note"}) STEP("text.same_answer", out(x)[k].dump() == out(y)[k].dump());

    // The entry as it was before MG-3953 (tests/cli/studio/toolsafety/census.golden.json at fb5dd0b012).
    const mcp::ToolRegistry roles = mcp::inAppRegistry();
    const auto* entry = roles.find("song.propose");
    STEP("text.roles_entry", entry && sha256Hex(entry->inputSchema.dump()) == "3721cb48a696fe137ac7e186544147bd5b6da3b6f02d41649b216fe38ffb4f1e" &&
                                 sha256Hex(entry->description) == "b04ee7505bed30d7dca8305378bcc1924bcdd3af7378f6de11c876f4caf46188");
    return {};
}

// Edge cases: a candidate made from a candidate, a candidate equal to the song, a song that moves on before it is opened.
std::string edges() {
    Harness h;
    const Opened o = openSong(h);
    STEP("edges.open", !o.project.empty());
    const std::string first = keep(h, o, softer);
    mgl::Project next = h.sessions->session(o.session)->candidates.at(first).project;
    lead(next.score).notes.back().velocity = 44;
    auto second = h.sessions->storeCandidate(o.session, o.project, next, first, "test", "{}");
    STEP("edges.keep", second.ok());
    STEP("edges.from_candidate", !isError(h.call("song.propose", byId(h.token(), o.session, second.value()->id))));
    const std::string same = keep(h, o, [](Composition&) {});
    const std::size_t branches = h.branches();
    const Json a = h.call("song.propose", byId(h.token(), o.session, same)), b = h.call("song.propose", byText(h.token(), h.person->head().envelope.score));
    STEP("edges.equal_song", isError(a) && text(a) == text(b) && h.branches() == branches);

    const Json s = out(h.call("workspace.open_session", Json::object()));
    const Json listed = out(h.call("workspace.list_projects", args({{"session_id", s["session_id"]}})))["projects"];
    STEP("edges.listed", listed.size() == 1);
    STEP("edges.moved_on", h.personEdits());
    const Json pid = listed.asArray()[0]["project_id"];
    STEP("edges.open_later", !isError(h.call("workspace.open_project", args({{"session_id", s["session_id"]}, {"project_id", pid}}))));
    const auto& late = h.sessions->session(s["session_id"].asString())->open.at(pid.asString());
    STEP("edges.opens_the_current_song", late.songToken == h.token() && noteText(late.project.score) == noteText(h.person->head().envelope.score));
    // The song that was opened before stays as it was, for reading.
    STEP("edges.old_one_stays", h.sessions->session(o.session)->open.at(o.project).songToken != h.token() &&
                                    !isError(h.call("score.summary", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}))));
    return {};
}

// MG-1492 FR-003: a drum fill before section B is kept on the promotion path that the other tools use, and the person's undo
// gives the song back exactly. Only the one bar before the section changes in the song, and only when it is promoted.
std::string fill() {
    using Heard = std::vector<std::tuple<std::string, Tick, Tick, int, int>>;
    const auto heard = [](const Composition& c, bool fillBar) {  // the notes of the drums in bar 4, or all the others
        const Tick from = c.timeMap.barToTick(3), to = c.timeMap.barToTick(4);
        Heard v;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if ((t.name == "DRUMS" && n.start >= from && n.start < to) == fillBar) v.emplace_back(t.name, n.start, n.duration, n.pitch, n.velocity);
        std::sort(v.begin(), v.end());
        return v;
    };
    Harness h({}, true, mcp::ProposeInput::ScoreOrCandidate, true);
    const Opened o = openSong(h);
    STEP("fill.open", !o.project.empty());
    const Composition song = h.svc->snapshot("main")->envelope.score;
    const std::string before = h.token();
    const Json f = h.call("rhythm.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)},
                                                {"base_revision", Json(h.sessions->session(o.session)->open.at(o.project).revision)},
                                                {"track", Json("DRUMS")}, {"strategy", Json("tr_drum_fill")}, {"seed", Json(9)}, {"fill_before", Json("B")}}));
    if (isError(f)) std::fprintf(stderr, "rhythm.apply: %s\n", text(f).c_str());
    STEP("fill.made", !isError(f));
    const std::string cid = out(f)["candidate_id"].asString();
    const Composition made = h.sessions->session(o.session)->candidates.at(cid).project.score;
    STEP("fill.changed", heard(made, true) != heard(song, true) && heard(made, false) == heard(song, false));
    const Json p = h.call("song.propose", byId(before, o.session, cid));
    if (isError(p)) std::fprintf(stderr, "song.propose: %s\n", text(p).c_str());
    STEP("fill.proposed", !isError(p) && h.token() == before);
    Json promote = args({{"candidate_revision", out(p)["candidate_revision"]}, {"candidate_hash", out(p)["candidate_hash"]}, {"into", Json("main")}});
    const Json shown = h.call("song.promote", promote);
    if (isError(shown)) std::fprintf(stderr, "song.promote, preview: %s\n", text(shown).c_str());
    STEP("fill.preview_only", !isError(shown) && h.token() == before);
    promote["base_revision"] = Json(before);
    promote["apply"] = Json(true);
    const Json done = h.call("song.promote", promote);
    if (isError(done)) std::fprintf(stderr, "song.promote: %s\n", text(done).c_str());
    STEP("fill.promoted", !isError(done) && h.token() != before);
    const Composition kept = h.svc->snapshot("main")->envelope.score;
    STEP("fill.kept_in_the_song", heard(kept, true) == heard(made, true) && heard(kept, false) == heard(song, false));
    STEP("fill.person_sees_it", h.person->refresh().ok() && h.person->canUndo());
    STEP("fill.undone", h.person->undo().ok());
    STEP("fill.exactly_as_before", toJson(h.svc->snapshot("main")->envelope.score).dump() == toJson(song).dump());
    return {};
}

// ---- the planted servers ----

const mcp::Candidate* candidateOf(const Json& a, mcp::ToolContext& ctx) {
    const auto* s = ctx.workspace->session(a["session_id"].asString());
    if (!s) return nullptr;
    const auto c = s->candidates.find(a["candidate_id"].asString());
    return c == s->candidates.end() ? nullptr : &c->second;
}

// The song as it stands under another title: the notes of before in a version that the workspace accepts as a change.
Json theOldSong(const Json& a, mcp::ToolContext& ctx) {
    Composition c = ctx.songWorkspace->snapshot("main")->envelope.score;
    c.title += " (copy)";
    return byText(a["base_revision"].asString(), c);
}
// Proposes the unchanged song instead of the candidate.
mcp::ToolOutcome proposesTheOldSong(const mcp::ToolHandler& real, const Json& a, mcp::ToolContext& ctx) {
    if (!candidateOf(a, ctx)) return real(a, ctx);
    return real(theOldSong(a, ctx), ctx);
}
// Takes the start revision from the current song, not from the time the song was listed.
mcp::ToolOutcome readsTheStartLate(const mcp::ToolHandler& real, const Json& a, mcp::ToolContext& ctx) {
    const auto* c = candidateOf(a, ctx);
    return c ? real(byText(a["base_revision"].asString(), c->project.score), ctx) : real(a, ctx);
}
// Puts the locked notes back without a word instead of refusing.
mcp::ToolOutcome ignoresLocks(const mcp::ToolHandler& real, const Json& a, mcp::ToolContext& ctx) {
    const auto* c = candidateOf(a, ctx);
    if (!c) return real(a, ctx);
    Composition score = c->project.score, head = ctx.songWorkspace->snapshot("main")->envelope.score;
    for (std::size_t t = 0; t < head.tracks.size(); ++t)
        for (std::size_t n = 0; n < head.tracks[t].notes.size(); ++n)
            if (head.tracks[t].notes[n].locked) score.tracks[t].notes[n] = head.tracks[t].notes[n];
    return real(byText(a["base_revision"].asString(), score), ctx);
}
// Uses the score when both ways are given.
mcp::ToolOutcome prefersTheScore(const mcp::ToolHandler& real, const Json& a, mcp::ToolContext& ctx) {
    if (!a.contains("score")) return real(a, ctx);
    return real(args({{"base_revision", a["base_revision"]}, {"score", a["score"]}}), ctx);
}
// Accepts a call without any song.
mcp::ToolOutcome acceptsNothing(const mcp::ToolHandler& real, const Json& a, mcp::ToolContext& ctx) {
    if (a.contains("score") || a.contains("candidate_id") || a.contains("session_id")) return real(a, ctx);
    return real(theOldSong(a, ctx), ctx);
}

int expectStep(const char* what, const std::string& got, const std::string& want) {
    if (got == want) return 0;
    std::fprintf(stderr, "mcp_propose_candidate_check: %s: stopped at '%s', expected '%s'\n", what, got.c_str(), want.c_str());
    return 1;
}
}  // namespace

MG_TEST_MAIN(mcp_propose_candidate_check) {
    int fails = 0;
    try {
        fails += expectStep("chain", chain({}), "");
        fails += expectStep("rules", rules({}), "");
        fails += expectStep("ids", ids({}), "");
        fails += expectStep("text", byTextAsBefore(), "");
        fails += expectStep("edges", edges(), "");
        fails += expectStep("fill", fill(), "");
        fails += expectStep("planted: the unchanged song is proposed", chain(proposesTheOldSong), "chain.stored_notes");
        fails += expectStep("planted: start revision read at the proposal", rules(readsTheStartLate), "rules.stale_new_base");
        fails += expectStep("planted: locks not checked", rules(ignoresLocks), "rules.locked");
        fails += expectStep("planted: the score wins when both are given", ids(prefersTheScore), "ids.both");
        fails += expectStep("planted: an empty call is accepted", ids(acceptsNothing), "ids.neither");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mcp_propose_candidate_check: exception: %s\n", e.what());
        return 1;
    }
    if (fails) {
        std::fprintf(stderr, "mcp_propose_candidate_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("mcp_propose_candidate_check: OK\n");
    return 0;
}
