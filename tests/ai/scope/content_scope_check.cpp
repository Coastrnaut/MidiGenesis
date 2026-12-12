// MG-1227 Qt-free check: statistics-only content scope for role tools. Contract:
// specs/1227-mg-1227-statistics-only-content-scope-for-remote-role-tools/contracts/content-scope.md.
//   AC-1 a recording mock records the tool list of every request: under statistics_only no request lists song_notes (session
//        and workspace binding), song_read has no include_score; every other tool stays offered.
//   AC-2 a scripted mock calling song_notes under statistics_only: the loop refuses it (tool.unknown), no handler runs, no
//        note event reaches any tool result, nothing is resent.
//   AC-3 the privacy summary states the scope (golden sentence); the default summary is byte-identical.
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
    check(isNoteEventTool("song.notes") && !isNoteEventTool("song.summary"), "note-event tool list");
    // AC-4 at table level: literal notes returns every entry unchanged.
    for (const auto& set : roleToolSets())
        for (const auto& e : set.tools) {
            const auto l = entryUnderScope(e, ContentScope::LiteralNotes);
            check(l && l->tool == e.tool && l->optional == e.optional && l->cls == e.cls, set.role + " " + e.tool + " unchanged");
            const auto s = entryUnderScope(e, ContentScope::StatisticsOnly);
            check(s.has_value() == !isNoteEventTool(e.tool), set.role + " " + e.tool + " withheld only when note-event");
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
            if (n != "song_notes") expected.push_back(n);
        check(lb == expected, set.role + ": statistics_only offers the default list minus song_notes");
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
        for (const auto& t : r.tools) check(t.name != "song_notes", "session: no song_notes in a sent tool list");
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
            if (n != "song_notes") expected.push_back(n);
        check(lb == expected, set.role + ": workspace statistics_only = default minus song_notes");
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
        for (const auto& t : r.tools) check(t.name != "song_notes", "workspace: no song_notes in a sent tool list");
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
                        "Role tools share statistics only: note events (song.notes) and the full score are not offered to the model.",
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
    privacySummary();
    if (failures) {
        std::printf("content_scope_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("content_scope_check: OK\n");
    return 0;
}
