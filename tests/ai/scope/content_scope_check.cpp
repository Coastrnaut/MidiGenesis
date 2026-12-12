// MG-1227 Qt-free check: statistics-only content scope for role tools. Contract:
// specs/1227-mg-1227-statistics-only-content-scope-for-remote-role-tools/contracts/content-scope.md.
//   AC-1 a recording mock records the tool list of every request: under statistics_only no request lists song_notes,
//        song_plan or song_motifs (session and workspace binding), song_read has no include_score; every other tool stays.
//   AC-2 a scripted mock calling song_notes under statistics_only: the loop refuses it (tool.unknown), no handler runs, no
//        note event reaches any tool result, nothing is resent.
//   AC-3 the privacy summary states the scope (golden sentence); the default summary is byte-identical.
//   AC-5 a song with patched notes: every song tool offered under statistics_only is called, and the whole of every recorded
//        request (system, turns, tool results, tool definitions) is searched for the planted note data. The literal scope
//        finds it (control).
//        Questions with many different guesses: the draft check and the propose tool answer the same for every guess and for
//        two songs that differ only in their notes; version reasons and content hashes are not given out.
//        Theme and harmony names (typed text) are replaced by handles, and a complete plan is not accepted as a proposal.
//   AC-6 only tools on the allowed list are offered or run: a tool nobody has classified is reported and refused.
//   AC-4 the default scope offers exactly the role's listed entries (song.notes included).
// Mock providers only: no key read, 0 real sends, 0 USD. Prints "content_scope_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kPlan = "MGL 1\nCOMPOSITION \"Scope check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

mgl::Project project() {
    mgl::Project p;
    p.plan = *mgl::parseText(kPlan).document;
    p.score = *mgl::compile(p.plan).composition;
    return p;
}

// Records every request it receives (the "offered tool list" evidence of AC-1) and answers from a script.
class RecordingProvider final : public ai::ModelProvider {
public:
    explicit RecordingProvider(std::vector<ai::StructuredResponse> script) : script_(std::move(script)) {}
    std::string name() const override { return "recording-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }  // a remote-style provider
    void cancel() override {}
    void resetCancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        requests.push_back(req);
        if (calls_ < script_.size()) return script_[calls_++];
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::vector<ai::StructuredRequest> requests;

private:
    std::vector<ai::StructuredResponse> script_;
    std::size_t calls_ = 0;
};

ai::StructuredResponse toolUse(std::vector<ai::ToolCall> calls) {
    ai::StructuredResponse r;
    r.ok = true;
    r.toolCalls = std::move(calls);
    r.stopReason = ai::StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    return r;
}
ai::StructuredResponse endTurn() {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "{}";
    r.stopReason = ai::StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    return r;
}
ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "mock-model";
    r.system = "You are the bass specialist.";
    r.turns = {{"user", "Tighten the bass.", {}, {}}};
    r.maxTokens = 400;
    return r;
}
std::vector<ai::ToolDefinition> defs(const std::vector<ai::ClientTool>& tools) {
    std::vector<ai::ToolDefinition> d;
    for (const auto& t : tools) d.push_back(t.definition);
    return d;
}
std::vector<std::string> names(const std::vector<ai::ClientTool>& tools) {
    std::vector<std::string> n;
    for (const auto& t : tools) n.push_back(t.definition.name);
    return n;
}
// Provider names withheld under statistics_only.
bool withheld(const std::string& n) { return n == "song_notes" || n == "song_plan" || n == "song_motifs" || n == "song_propose"; }
bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
// The provider name of an MCP-style tool name (dots become underscores).
std::string providerName(std::string s) {
    std::replace(s.begin(), s.end(), '.', '_');
    return s;
}
bool songReadOffersIncludeScore(const std::vector<ai::ClientTool>& tools) {
    for (const auto& t : tools)
        if (t.definition.name == "song_read") return t.definition.inputSchema["properties"].contains("include_score");
    return false;
}

// AC-2: the scripted song_notes call is refused and no tool result carries a note event.
void refusedNotesCall(ai::ToolLoopResult& loop, const std::string& where) {
    check(!loop.ok && loop.failure.code == "tool.unknown", where + ": song_notes call refused as tool.unknown, got " + loop.failure.code);
    check(loop.toolCallsExecuted == 0, where + ": no handler ran");
    bool anyNotes = false;
    for (const auto& turn : loop.transcript)
        for (const auto& r : turn.toolResults) anyNotes = anyNotes || r.content.find("\"pitch\"") != std::string::npos;
    check(!anyNotes, where + ": no note event in any tool result");
    check(loop.providerCalls == 1, where + ": nothing resent after the refusal");
}

void scopeNames() {
    check(contentScopeName(ContentScope::LiteralNotes) == "literal_notes" && contentScopeName(ContentScope::StatisticsOnly) == "statistics_only",
          "scope names");
    check(contentScopeFromName("statistics-only") == ContentScope::StatisticsOnly && contentScopeFromName("literal_notes") == ContentScope::LiteralNotes,
          "scope parse (CLI and canonical spelling)");
    check(!contentScopeFromName("notes") && !contentScopeFromName(""), "unknown scope names refused");
    check(isNoteEventTool("song.notes") && isNoteEventTool("song.plan") && isNoteEventTool("song.motifs") && !isNoteEventTool("song.summary"),
          "note-event tool list");
    // AC-4 at table level: literal notes returns every entry unchanged.
    for (const auto& set : roleToolSets())
        for (const auto& e : set.tools) {
            const auto l = entryUnderScope(e, ContentScope::LiteralNotes);
            check(l && l->tool == e.tool && l->optional == e.optional && l->cls == e.cls, set.role + " " + e.tool + " unchanged");
            const auto s = entryUnderScope(e, ContentScope::StatisticsOnly);
            check(s.has_value() == !isWithheldTool(e.tool), set.role + " " + e.tool + " withheld only when it needs or gives note material");
        }
}

void sessionBinding(const SnapshotPtr& snap, const mcp::ToolRegistry& registry) {
    for (const auto& set : roleToolSets()) {
        auto literal = std::make_shared<RoleToolPolicy>();
        literal->registryTool = mcp::registryToolResolver(registry);
        auto stats = std::make_shared<RoleToolPolicy>(*literal);
        stats->contentScope = ContentScope::StatisticsOnly;
        RoleToolSession a(set.role, snap, literal), b(set.role, snap, stats);
        const auto la = names(a.clientTools(std::nullopt)), lb = names(b.clientTools(std::nullopt));
        // AC-4: default offers every session entry, song.notes included where listed.
        check(la.size() == roleToolEntries(set.role, ToolBinding::Session).size(), set.role + ": default offers every session entry");
        std::vector<std::string> expected;
        for (const auto& n : la)
            if (!withheld(n)) expected.push_back(n);
        check(lb == expected, set.role + ": statistics_only offers the default list minus the note-material tools");
    }
    // AC-1 + AC-2 through a recording mock in the session binding.
    auto stats = std::make_shared<RoleToolPolicy>();
    stats->registryTool = mcp::registryToolResolver(registry);
    stats->contentScope = ContentScope::StatisticsOnly;
    RoleToolSession s("bass_specialist", snap, stats);
    const auto tools = s.clientTools(std::nullopt);
    Json notesInput = Json::object();
    notesInput["track"] = "MEL";
    notesInput["from_bar"] = 1;
    notesInput["to_bar"] = 2;
    RecordingProvider p({toolUse({{"c1", "song_notes", notesInput}}), endTurn()});
    auto req = request();
    req.tools = defs(tools);
    auto loop = s.run(p, req, tools, {});
    check(!p.requests.empty(), "session: the mock recorded the request");
    for (const auto& r : p.requests)
        for (const auto& t : r.tools) check(!withheld(t.name), "session: no note-material tool in a sent tool list");
    refusedNotesCall(loop, "session");
    // Literal notes: the same call runs and returns note events (the default is unchanged).
    auto literal = std::make_shared<RoleToolPolicy>(*stats);
    literal->contentScope = ContentScope::LiteralNotes;
    RoleToolSession d("bass_specialist", snap, literal);
    const auto dtools = d.clientTools(std::nullopt);
    RecordingProvider q({toolUse({{"c1", "song_notes", notesInput}}), endTurn()});
    auto dreq = request();
    dreq.tools = defs(dtools);
    auto dloop = d.run(q, dreq, dtools, {});
    bool listed = false;
    for (const auto& t : q.requests.front().tools) listed = listed || t.name == "song_notes";
    check(listed && dloop.ok && dloop.toolCallsExecuted == 1, "session default: song_notes offered and run");
}

void workspaceBinding(const mgl::Project& proj, const mcp::ToolRegistry& registry) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Scope check").value();
    auto head = svc.snapshot("main").value();
    ws::ChangeRequest seed{"main", head.token.str(), ws::envelopeFromScore(proj.score).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
    check(svc.commit(seed, ws::Actor::user()).ok(), "workspace seed commit");
    for (const auto& set : roleToolSets()) {
        mcp::RoleToolRun ra, rb, rc;
        auto a = mcp::buildRoleClientTools(registry, set.role, svc, ra);
        auto c = mcp::buildRoleClientTools(registry, set.role, svc, rc, ContentScope::LiteralNotes);
        auto b = mcp::buildRoleClientTools(registry, set.role, svc, rb, ContentScope::StatisticsOnly);
        check(a.ok() && b.ok() && c.ok(), set.role + ": workspace tools build");
        if (!a.ok() || !b.ok() || !c.ok()) continue;
        const auto la = names(a.value()), lb = names(b.value());
        check(la == names(c.value()), set.role + ": default argument equals literal_notes");
        std::vector<std::string> expected;
        for (const auto& n : la)
            if (!withheld(n)) expected.push_back(n);
        check(lb == expected, set.role + ": workspace statistics_only = default minus the note-material tools");
        if (has(la, "song_read")) {
            check(songReadOffersIncludeScore(a.value()), set.role + ": default song_read offers include_score");
            check(!songReadOffersIncludeScore(b.value()), set.role + ": statistics_only song_read has no include_score");
        }
        for (const auto& e : roleToolEntries(set.role, ToolBinding::Workspace))
            if (isNoteEventTool(e.tool)) check(has(la, providerName(e.tool)), set.role + ": default offers " + e.tool);
    }
    // AC-1 + AC-2 through a recording mock in the workspace binding (studio role run's path).
    mcp::RoleToolRun run;
    auto tools = mcp::buildRoleClientTools(registry, "bass_specialist", svc, run, ContentScope::StatisticsOnly).value();
    Json notesInput = Json::object();
    notesInput["track"] = "MEL";
    notesInput["from_bar"] = 1;
    notesInput["to_bar"] = 2;
    RecordingProvider p({toolUse({{"c1", "song_notes", notesInput}}), endTurn()});
    auto req = request();
    req.tools = defs(tools);
    auto loop = ai::runToolLoop(p, req, tools, {});
    for (const auto& r : p.requests)
        for (const auto& t : r.tools) check(!withheld(t.name), "workspace: no note-material tool in a sent tool list");
    refusedNotesCall(loop, "workspace");
    check(run.calls.empty(), "workspace: no registry or song tool ran");
    // A song_read call with include_score under statistics_only is invalid input for the offered schema: no score text.
    Json readInput = Json::object();
    readInput["include_score"] = true;
    RecordingProvider r2({toolUse({{"c2", "song_read", readInput}}), endTurn()});
    auto loop2 = ai::runToolLoop(r2, req, tools, {});
    bool score = false;
    for (const auto& turn : loop2.transcript)
        for (const auto& res : turn.toolResults) score = score || res.content.find("\"notes\"") != std::string::npos;
    check(!score, "workspace: song_read never returns the score under statistics_only");
}

// ---- AC-5: no note data in anything sent ----
// The patched notes use values that occur nowhere else in the song: velocities 113 and 109, lengths of 7/64 and 11/64.
const char* kPatchedPlan = "MGL 1\nCOMPOSITION \"Scope patch\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                           "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                           "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n"
                           "PATCH TRACK MEL BARS 2..2 { NOTE F#6 AT BAR 2 BEAT 4 LENGTH 7/64 VELOCITY 113; "
                           "NOTE A#6 AT BAR 2 BEAT 4 LENGTH 11/64 VELOCITY 109 }\n";

// Everything a provider request carries, as one text.
std::string sentText(const ai::StructuredRequest& r) {
    std::string s = r.system + "\n" + r.model + "\n";
    if (r.outputSchema) s += r.outputSchema->dump() + "\n";
    for (const auto& t : r.tools) s += t.name + " " + t.description + " " + t.inputSchema.dump() + "\n";
    for (const auto& t : r.turns) {
        s += t.role + ": " + t.text + "\n";
        for (const auto& c : t.toolCalls) s += c.name + " " + c.input.dump() + "\n";
        for (const auto& x : t.toolResults) s += x.content + "\n";
    }
    return s;
}

// The planted note data and the field names of a note event found in the tool results of every recorded request.
std::vector<std::string> noteDataIn(const std::vector<ai::StructuredRequest>& requests) {
    std::vector<std::string> found;
    auto look = [&found](const std::string& text, const std::vector<std::string>& needles) {
        for (const auto& n : needles)
            if (text.find(n) != std::string::npos && !has(found, n)) found.push_back(n);
    };
    for (const auto& r : requests) {
        look(sentText(r), {"F#6", "A#6", "7/64", "11/64", "VELOCITY 113", "VELOCITY 109", "MOTIF C5"});
        for (const auto& t : r.turns)
            for (const auto& x : t.toolResults)
                look(x.content, {"\"pitch\":", "\"velocity\":", "\"duration\":", "\"durations\":", "\"degrees\":", "\"tick_in_bar\":", "\"start\":",
                                 "PATCH ", "MOTIF ", "NOTE "});
    }
    return found;
}

// One call per offered tool that can see the song. The other offered tools get no song: they compute from their input.
std::vector<ai::ToolCall> songCalls(const std::vector<ai::ClientTool>& tools) {
    std::vector<ai::ToolCall> calls;
    for (const auto& t : tools) {
        const std::string& n = t.definition.name;
        if (n.rfind("song_", 0) != 0 || n == "song_propose" || n == "song_propose_change") continue;
        Json in = Json::object();
        if (n == "song_harmony" || n == "song_notes") {
            in["from_bar"] = 1;
            in["to_bar"] = 2;
        }
        if (n == "song_notes") in["track"] = "MEL";
        if (n == "song_metrics") in["family"] = "pitch";
        if (n == "song_check_draft") {
            // a real change of the patched track, so the dry run, the footprint and the metrics all run
            in["kind"] = "transaction";
            in["draft"] = R"J({"ops":[{"op":"adjust_track","track":"MEL","transpose":1}]})J";
            in["family"] = "pitch";
        }
        calls.push_back({"c" + std::to_string(calls.size() + 1), n, in});
    }
    return calls;
}

void noNoteDataSent(const mcp::ToolRegistry& registry) {
    auto parsed = mgl::parseText(kPatchedPlan);
    check(parsed.ok(), "patched plan parses");
    if (!parsed.ok()) return;
    mgl::Project proj;
    proj.plan = *parsed.document;
    auto compiled = mgl::compile(proj.plan);
    check(compiled.composition.has_value(), "patched plan compiles");
    if (!compiled.composition) return;
    proj.score = *compiled.composition;
    auto created = CompositionState::create(proj);
    check(created.ok(), "patched state");
    if (!created.ok()) return;
    const auto snap = created.state->current();
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Scope patch").value();
    auto head = svc.snapshot("main").value();
    ws::ChangeRequest seed{"main", head.token.str(), ws::envelopeFromProject(proj).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
    check(svc.commit(seed, ws::Actor::user()).ok(), "patched workspace commit");

    for (const auto& set : roleToolSets())
        for (const auto scope : {ContentScope::LiteralNotes, ContentScope::StatisticsOnly})
            for (const bool workspace : {false, true}) {
                const std::string where = set.role + (workspace ? " workspace " : " session ") + std::string(contentScopeName(scope));
                auto policy = std::make_shared<RoleToolPolicy>();
                policy->registryTool = mcp::registryToolResolver(registry);
                policy->contentScope = scope;
                RoleToolSession session(set.role, snap, policy);
                mcp::RoleToolRun run;
                std::vector<ai::ClientTool> tools;
                if (workspace) {
                    auto built = mcp::buildRoleClientTools(registry, set.role, svc, run, scope);
                    check(built.ok(), where + ": tools build");
                    if (built.ok()) tools = built.value();
                } else {
                    tools = session.clientTools(std::nullopt);
                }
                const auto calls = songCalls(tools);
                if (calls.empty()) continue;  // roles that never consult a provider
                std::vector<ai::StructuredResponse> script;
                for (const auto& c : calls) script.push_back(toolUse({c}));
                script.push_back(endTurn());
                RecordingProvider p(script);
                auto req = request();
                req.system += roleToolGuidance(set.role, names(tools), scope);
                req.tools = defs(tools);
                ai::ToolLoopOptions opts;
                opts.maxIterations = static_cast<int>(calls.size()) + 2;
                auto loop = ai::runToolLoop(p, req, tools, opts);
                check(loop.ok && loop.toolCallsExecuted == static_cast<int>(calls.size()), where + ": every song tool ran " + loop.failure.code);
                const auto found = noteDataIn(p.requests);
                if (scope == ContentScope::StatisticsOnly) {
                    std::string list;
                    for (const auto& f : found) list += " [" + f + "]";
                    check(found.empty(), where + ": note data sent:" + list);
                    for (const auto& r : p.requests) check(sentText(r).find("song_plan") == std::string::npos, where + ": no mention of song_plan");
                } else if (has(names(tools), "song_plan")) {
                    check(has(found, "VELOCITY 113"), where + ": control, the literal scope sends the patched note");
                }
            }
}

// ---- AC-5: no note can be worked out by asking again and again ----

Json draftInput(const char* kind, const std::string& draft, const char* family = "") {
    Json in = Json::object();
    in["kind"] = kind;
    in["draft"] = draft;
    in["family"] = family;
    return in;
}
Json changeInput(const char* kind, const std::string& change) {
    Json in = Json::object();
    in["kind"] = kind;
    in["change"] = change;
    in["reason"] = "try";
    return in;
}

// One song with the given theme, patched note and one locked melody note; everything else is the same for every song.
std::optional<mgl::Project> songWithNotes(const std::string& motif, const std::string& rhythm, const std::string& patchNote, bool lockFirst) {
    auto parsed = mgl::parseText("MGL 1\nCOMPOSITION \"Probe\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                                 "SECTION A 2 BARS\nSECTION B 2 BARS\nHARMONY main { C | G }\n"
                                 "THEME T { MOTIF " + motif + "; RHYTHM " + rhythm + " }\n"
                                 "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n"
                                 "PATCH TRACK MEL BARS 2..2 { NOTE " + patchNote + " AT BAR 2 BEAT 4 LENGTH 1/8 VELOCITY 100 }\n");
    if (!parsed.ok()) return std::nullopt;
    mgl::Project p;
    p.plan = *parsed.document;
    auto c = mgl::compile(p.plan);
    if (!c.composition) return std::nullopt;
    p.score = *c.composition;
    if (lockFirst)
        for (auto& t : p.score.tracks)
            if (t.name == "MEL" && !t.notes.empty()) t.notes.front().locked = true;
    return p;
}

// The answers of the draft check and the propose tool to a fixed list of guesses, for one song and scope.
// The guesses name the theme and the harmony by handle; with literal notes the same guesses use the real names.
std::string withRealNames(std::string text) {
    for (const auto& [handle, name] : {std::pair<std::string, std::string>{"theme_1", "T"}, {"harmony_1", "main"}})
        if (const auto at = text.find(handle); at != std::string::npos) text.replace(at, handle.size(), name);
    return text;
}

std::vector<std::string> answersTo(const mgl::Project& song, ContentScope scope, const std::vector<std::pair<std::string, std::string>>& guesses) {
    std::vector<std::string> out;
    auto created = CompositionState::create(song);
    check(created.ok(), "probe state");
    if (!created.ok()) return out;
    auto policy = std::make_shared<RoleToolPolicy>();
    policy->contentScope = scope;
    for (const auto& [kind, guess] : guesses) {
        const std::string text = scope == ContentScope::LiteralNotes ? withRealNames(guess) : guess;
        RoleToolSession session("melody_specialist", created.state->current(), policy);  // new per guess: the limit is per step
        for (const auto& t : session.clientTools(std::nullopt)) {
            if (t.definition.name == "song_check_draft") out.push_back(t.handler(draftInput(kind.c_str(), text, "pitch")).content);
            if (t.definition.name == "song_propose_change") out.push_back(t.handler(changeInput(kind.c_str(), text)).content);
        }
    }
    return out;
}

void guessesRevealNothing() {
    const auto one = songWithNotes("C5 E5 G5 R", "1/4 1/4 1/4 1/4", "F#6", true);
    const auto two = songWithNotes("D5 A5 R B4", "1/8 1/8 1/4 1/2", "D3", false);
    check(one && two, "both probe songs compile");
    if (!one || !two) return;

    // Probe 1: guess the theme note by note (the first guess has note 1 right) and then the rhythm.
    std::vector<std::pair<std::string, std::string>> themes;
    for (const char* m : {R"(["C5","C5","C5","C5"])", R"(["E5","E5","E5","E5"])", R"(["C5","E5","G5","r"])", R"(["D5","A5","r","B4"])"})
        for (const char* r : {R"(["1/4","1/4","1/4","1/4"])", R"(["1/8","1/8","1/4","1/2"])"})
            themes.push_back({"transaction", std::string(R"({"ops":[{"op":"replace_motif","theme":"theme_1","motif":)") + m + R"(,"rhythm":)" + r + "}]}"});
    // Probe 2: transpose by every step; the step where it stops being allowed would give the exact pitches.
    std::vector<std::pair<std::string, std::string>> steps;
    for (int k = -127; k <= 127; ++k)
        if (k != 0) steps.push_back({"transaction", R"({"ops":[{"op":"adjust_track","track":"MEL","transpose":)" + std::to_string(k) + "}]}"});
    // Other changes whose real result depends on the notes, refused changes, and complete plans (locked notes).
    std::vector<std::pair<std::string, std::string>> others = {
        {"transaction", R"({"ops":[{"op":"adjust_track","track":"MEL","velocity_offset":20}]})"},
        {"transaction", R"({"ops":[{"op":"regenerate_phrase","track":"BASS","section":"A","seed":3}]})"},
        {"transaction", R"({"ops":[{"op":"revise_chord","harmony":"harmony_1","bar":1,"chords":["Am"]}]})"},
        {"transaction", R"({"ops":[{"op":"replace_motif","theme":"NONE","motif":["C5"],"rhythm":["1/4"]}]})"},
        {"transaction", R"({"ops":[{"op":"regenerate_phrase","track":"MEL","section":"A","seed":3}]})"},
        {"transaction", R"({"ops":[{"op":"replace_motif","theme":"T","motif":["C5"],"rhythm":["1/4"]}]})"},
        {"transaction", "not a patch"},
    };
    for (const char* m : {"C5 E5 G5 R", "D5 A5 R B4"})
        others.push_back({"plan", std::string("MGL 1\nCOMPOSITION \"Probe\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nSECTION B 2 BARS\n"
                                              "HARMONY main { C | G }\nTHEME T { MOTIF ") + m + "; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK MEL { ROLE lead; THEME T }\n"
                                              "TRACK BASS { ENGINE bass_octave; ROLE bass }\n"});

    for (const auto* list : {&themes, &steps, &others}) {
        const auto a = answersTo(*one, ContentScope::StatisticsOnly, *list), b = answersTo(*two, ContentScope::StatisticsOnly, *list);
        check(a.size() == list->size() * 2, "both tools answered every guess");
        check(a == b, "two songs that differ only in their notes get the same answers");
        for (const auto& text : a)
            for (const char* hint : {"footprint", "plan@", "/themes", "motif/", "rhythm/", "note ", "with_change", "metrics\":", "MIDI 0..127"})
                check(text.find(hint) == std::string::npos, std::string("an answer holds '") + hint + "': " + text);
    }
    for (const auto* list : {&themes, &steps}) {  // every guess of one kind gets the same answer, right or wrong
        const auto a = answersTo(*one, ContentScope::StatisticsOnly, *list);
        for (std::size_t i = 2; i < a.size(); ++i) check(a[i] == a[i % 2], "guess " + std::to_string(i / 2) + " is answered like the first: " + a[i]);
        check(!a.empty() && a.front().find("\"accepted\":true") != std::string::npos, "a well-formed guess is accepted");
    }
    // Controls: with literal notes the same questions do tell the notes, so these probes can find the leak.
    const auto literalThemes = answersTo(*one, ContentScope::LiteralNotes, themes);
    const auto literalSteps = answersTo(*one, ContentScope::LiteralNotes, steps);
    check(std::set<std::string>(literalThemes.begin(), literalThemes.end()).size() > 2, "control: literal notes answer theme guesses differently");
    check(std::set<std::string>(literalSteps.begin(), literalSteps.end()).size() > 2, "control: literal notes answer transpose guesses differently");
}

// AC-6: the list names what is allowed, so a new tool is withheld until someone has classified it.
void newToolsAreWithheld(const mcp::ToolRegistry& registry) {
    std::string open;
    for (const auto& t : unclassifiedTools(roleToolSets())) open += " " + t;
    check(open.empty(), "tools listed by a role but not classified for statistics only:" + open);
    RoleToolSet planted{"bass_specialist", {}};
    planted.tools.push_back({"song.summary", ToolClass::Read, {}, ToolSource::Song, ToolAvailability::Both});
    planted.tools.push_back({"song.new_tool", ToolClass::Read, {}, ToolSource::Song, ToolAvailability::Both});
    check(unclassifiedTools({planted}) == std::vector<std::string>{"song.new_tool"}, "a planted unclassified tool is reported");
    check(isWithheldTool("song.new_tool") && !entryUnderScope(planted.tools[1], ContentScope::StatisticsOnly), "both bindings leave an unclassified tool out");
    // Every registry tool that reads the song is withheld or on the list on purpose.
    for (const auto* spec : registry.tools())
        if (spec->name.rfind("song.", 0) == 0 || spec->name.rfind("score.", 0) == 0 || spec->name.rfind("workspace.", 0) == 0)
            check(isWithheldTool(spec->name) || spec->name == "song.read" || spec->name == "song.history", spec->name + " is withheld");
}

// The run-time refusal, the handles and the refused plan.
void handlesAndPlans() {
    auto parsed = mgl::parseText("MGL 1\nCOMPOSITION \"Names\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\n"
                                 "HARMONY H_Fs6 { C | G }\nTHEME C5_E5_G5 { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                                 "TRACK MEL { ROLE lead; THEME C5_E5_G5 }\n");
    check(parsed.ok(), "named plan parses");
    if (!parsed.ok()) return;
    mgl::Project song;
    song.plan = *parsed.document;
    song.score = *mgl::compile(song.plan).composition;
    auto created = CompositionState::create(song);
    check(created.ok(), "named state");
    if (!created.ok()) return;
    SongToolTarget target;
    target.snapshot = created.state->current();
    target.role = "melody_specialist";
    target.scope = ContentScope::StatisticsOnly;
    std::vector<ChangeRequest> staged;
    target.propose = [&staged](const ProposedChange& c) -> Result<Json> {
        staged.push_back(c.request);
        Json j = Json::object();
        j["staged"] = true;
        return j;
    };
    for (const char* tool : {"song.notes", "song.new_tool"}) {
        const auto r = runSongTool(tool, Json::object(), target);
        check(!r.ok && r.content.find("orch.songtool.unavailable") != std::string::npos, std::string(tool) + " does not run: " + r.content);
    }
    const auto summary = runSongTool("song.summary", Json::object(), target);
    const Json s = Json::parse(summary.content).value();
    check(s["themes"].size() == 1 && s["themes"].asArray()[0]["name"].asString() == "theme_1" && s["harmonies"].asArray()[0]["name"].asString() == "harmony_1" &&
              s["harmonies"].asArray()[0]["bars"].asInt() == 2,
          "the summary lists handles: " + summary.content);
    std::string answers = summary.content;
    auto change = [&](const char* kind, const std::string& text) {
        Json in = Json::object();
        in["kind"] = kind;
        in["change"] = text;
        in["reason"] = "try";
        const auto r = runSongTool("song.propose_change", in, target);
        answers += r.content;
        return r;
    };
    const auto byHandle = change("transaction", R"({"ops":[{"op":"replace_motif","theme":"theme_1","motif":["D5","r"],"rhythm":["1/4","1/4"]},{"op":"revise_chord","harmony":"harmony_1","bar":1,"chords":["Am"]}]})");
    check(byHandle.ok && staged.size() == 1, "a patch with handles is staged: " + byHandle.content);
    if (staged.size() == 1)
        check(staged[0].transaction.ops[0].theme == "C5_E5_G5" && staged[0].transaction.ops[1].harmony == "H_Fs6", "the staged change has the real names");
    const auto byName = change("transaction", R"({"ops":[{"op":"replace_motif","theme":"C5_E5_G5","motif":["D5"],"rhythm":["1/4"]}]})");
    const auto byGuess = change("transaction", R"({"ops":[{"op":"replace_motif","theme":"D5_E5_G5","motif":["D5"],"rhythm":["1/4"]}]})");
    check(!byName.ok && byName.content == byGuess.content, "a right and a wrong name get the same refusal: " + byName.content);
    const auto plan = change("plan", kPlan), noPlan = change("plan", "not a plan");
    check(!plan.ok && plan.content == noPlan.content && plan.content.find("patch") != std::string::npos, "a complete plan is refused: " + plan.content);
    check(staged.size() == 1, "only the patch was staged");
    check(answers.find("C5_E5_G5") == std::string::npos && answers.find("H_Fs6") == std::string::npos, "no answer holds a real name: " + answers);
}

// Version reasons are typed by a person and can name a note; a revision token holds the score's content hash.
void versionTextsWithheld(const mgl::Project& proj, const mcp::ToolRegistry& registry) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Reasons").value();
    auto head = svc.snapshot("main").value();
    ws::ChangeRequest seed{"main", head.token.str(), ws::envelopeFromScore(proj.score).value(), ws::ChangeKind::ManualEdit,
                           "raised the last note to PLANTED-F#6", "song", {}};
    check(svc.commit(seed, ws::Actor::user()).ok(), "commit with a typed reason");
    const std::string token = svc.snapshot("main").value().token.str();
    const std::string hash = token.substr(token.rfind('-') + 1);
    for (const auto scope : {ContentScope::LiteralNotes, ContentScope::StatisticsOnly}) {
        std::string texts;
        for (const char* role : {"independent_critic", "melody_specialist"}) {
            mcp::RoleToolRun run;
            auto tools = mcp::buildRoleClientTools(registry, role, svc, run, scope);
            check(tools.ok(), "version tools build");
            if (!tools.ok()) continue;
            for (const auto& t : tools.value())
                if (t.definition.name == "song_history" || t.definition.name == "song_read") {
                    const auto r = t.handler(Json::object());
                    check(r.ok, t.definition.name + " answers: " + r.content);
                    texts += r.content;
                }
        }
        const bool reason = texts.find("PLANTED-F#6") != std::string::npos, hashed = texts.find(hash) != std::string::npos;
        if (scope == ContentScope::StatisticsOnly) check(!reason && !hashed && texts.find("sequence") != std::string::npos, "no reason and no content hash: " + texts);
        else check(reason && hashed, "control: literal notes give the reason and the token");
    }
}

// A role that cannot store a change in this scope is told so.
void guidanceSaysWhatIsMissing() {
    const std::string without = roleToolGuidance("bass_specialist", {"song_summary", "song_check_draft"}, ContentScope::StatisticsOnly);
    check(without.find("statistics only") != std::string::npos && without.find("No change can be stored here") != std::string::npos, "workspace guidance");
    const std::string with = roleToolGuidance("bass_specialist", {"song_summary", "song_check_draft", "song_propose_change"}, ContentScope::StatisticsOnly);
    check(with.find("statistics only") != std::string::npos && with.find("No change can be stored here") == std::string::npos, "session guidance");
    check(roleToolGuidance("bass_specialist", {"song_summary"}).find("statistics only") == std::string::npos, "default guidance unchanged");
}

void privacySummary() {
    ai::PrivacySummaryInput in;
    in.provider = ai::ProviderKind::Claude;
    in.remote = true;
    in.model = "claude-opus";
    const std::string before = ai::privacySummaryText(ai::describeWhatIsSent(in));
    check(before.find("statistics only") == std::string::npos, "default summary has no scope statement");
    ai::PrivacySummaryInput stats = in;
    stats.statisticsOnlyRoleTools = true;
    const auto s = ai::describeWhatIsSent(stats);
    int n = 0;
    std::size_t at = 0;
    for (std::size_t i = 0; i < s.statements.size(); ++i)
        if (s.statements[i].id == "content_scope") {
            ++n;
            at = i;
        }
    check(n == 1, "exactly one content_scope statement");
    check(n == 1 && at > 0 && s.statements[at - 1].id == "score_context" && !s.statements[at].sent, "content_scope follows score_context, sent=false");
    check(n == 1 && s.statements[at].text ==
                        "Role tools share statistics only: note events (song.notes), the plan text (song.plan), motifs (song.motifs) and the full "
                            "score are not offered to the model.",
          "content_scope golden sentence");
    // Golden: the statistics-only text is the default text with exactly that one line inserted after the score_context line.
    const std::string text = ai::privacySummaryText(s);
    const std::string line = std::string("- ") + ai::kStatisticsOnlyStatement + "\n";
    const auto pos = text.find(line);
    check(pos != std::string::npos && text.substr(0, pos) + text.substr(pos + line.size()) == before, "statistics-only text = default + one line");
    // The flag changes nothing when nothing is sent.
    ai::PrivacySummaryInput off;
    off.statisticsOnlyRoleTools = true;
    ai::PrivacySummaryInput off0;
    check(ai::privacySummaryText(ai::describeWhatIsSent(off)) == ai::privacySummaryText(ai::describeWhatIsSent(off0)), "offline summary unchanged");
}

}  // namespace

MG_TEST_MAIN(content_scope_check) {
    const auto proj = project();
    auto created = CompositionState::create(proj);
    check(created.ok(), "state");
    if (!created.ok()) return 1;
    const auto snap = created.state->current();
    const auto registry = mcp::inAppRegistry();
    scopeNames();
    sessionBinding(snap, registry);
    workspaceBinding(proj, registry);
    noNoteDataSent(registry);
    guessesRevealNothing();
    newToolsAreWithheld(registry);
    handlesAndPlans();
    versionTextsWithheld(proj, registry);
    guidanceSaysWhatIsMissing();
    privacySummary();
    if (failures) {
        std::printf("content_scope_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("content_scope_check: OK\n");
    return 0;
}
