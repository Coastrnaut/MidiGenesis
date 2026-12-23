// MG-747 (R6-159): the read-only MCP tool evaluate.critique_support (clients show it as evaluate_critique_support).
// A thin serialiser over the mg_core critique guard (include/midigenesis/orchestration/critique_check_guard.h): the
// critique text is split into statements and each is labelled supported, contradicted, unsupported or not checkable
// against the facts given (MG-701 per-song shape) or measured from an opened project or candidate (registered metric
// values, sections and the independent critic's findings). Contradicted and unsupported statements are marked in a
// copy, never removed. Changes nothing. MG-2172: offered to the independent critic as a song-bound role tool (the bound song's main head). Qt-free, offline.
// Contract: specs/747-mg-747-critique-check-studio-command-mcp-tool-and-comme/contracts/critique-check.md.
#include <string>

#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/critique_evidence.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/workspace/service.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;

ToolOutcome critiqueSupport(const Json& a, ToolContext& ctx) {
    const std::string text = a["critique"].asString();
    orch::CritiqueFactSet facts;
    std::string source;
    if (a.contains("facts")) {
        if (a.contains("project_id")) return fail("mcp.critique.facts_source", "give facts or a project, not both", "/facts");
        const Json& f = a["facts"];
        if (!f["facts"].isArray()) return fail("mcp.critique.bad_facts", "facts must hold a 'facts' list (MG-701 per-song shape)", "/facts");
        for (const auto& x : f["facts"].asArray())
            if (!x.isObject() || !x["id"].isString() || !x["kind"].isString() || !x["metric"].isString())
                return fail("mcp.critique.bad_facts", "every fact needs string 'id', 'kind' and 'metric'", "/facts");
        Json song = f;
        if (!song["sections"].isArray()) song["sections"] = Json::array();
        facts = orch::critiqueFactSetFromJson(song);
        source = "file";
    } else if (ctx.songWorkspace && a.contains("project_id") && !a.contains("session_id") && !a.contains("candidate_id")) {
        // MG-2172: the in-app role bridge binds this tool to its song workspace and fills in project_id; the facts are
        // measured from that song's main head. Another project id is refused.
        auto snap = ctx.songWorkspace->snapshot("main");
        if (!snap.ok()) return fail(snap.error().code, snap.error().message, "/project_id");
        if (snap.value().workspace.str() != a["project_id"].asString(""))
            return fail("mcp.critique.unknown_project", "unknown project id; the check reads the bound song only", "/project_id");
        orch::CriticInput input;
        input.score = snap.value().envelope.score;
        facts = orch::critiqueFactsFromScore(input.score, orch::critique(input));
        source = "song";
    } else {
        auto t = resolveTarget(a, ctx);
        if (!t.ok()) return fail(t.error());
        orch::CriticInput input;
        input.score = t.value().shown();
        facts = orch::critiqueFactsFromScore(input.score, orch::critique(input));
        source = "song";
    }
    const auto check = orch::checkCritique(text, facts);
    Json r = orch::critiqueCheckJson(check, text);
    r["facts_source"] = source;
    r["basis"] = "support of statements by measured facts; not musical judgement";
    if (a["sources"].asBool(false)) r["sources"] = orch::critiqueSourcesJson(orch::critiqueSources(check, facts));  // MG-2705
    if (a.contains("tool_results")) {
        auto ids = orch::resultIdsFromJson(a["tool_results"]);
        if (!ids.ok()) return fail("mcp.critique.bad_tool_results", ids.error().message, "/tool_results");
        r["citations"] = orch::critiqueCitationsJson(orch::critiqueCitations(check, ids.value()));
    }
    return ok(std::move(r));
}


}  // namespace

void registerCritiqueCheckTools(ToolRegistry& r) {
    addTool(r, "evaluate.critique_support", "Check a critique against measured facts",
            "Splits critique text (provider commentary, critic text, a stored critique) into atomic statements and labels each "
            "supported, contradicted (number outside its stated precision, wrong locator or direction), unsupported (unknown "
            "metric or no matching fact) or not_checkable (taste, advice, listening), against the facts given (MG-701 per-song "
            "shape {facts, sections}) or measured from an opened project or candidate (registered metric values, its sections "
            "and the independent critic's findings). Returns the statement map, counts, an outcome (all_supported or "
            "unsupported_present) and the text with contradicted and unsupported statements marked, never removed. Support "
            "by measured facts is not a judgement of musical quality. Read only; changes nothing.",
            parse(R"J({"type":"object","additionalProperties":false,"required":["critique"],"properties":{
              "critique":{"type":"string","minLength":0,"maxLength":262144,"description":"the critique text"},
              "facts":{"type":"object","additionalProperties":false,"required":["facts"],"description":"facts in the MG-701 per-song shape {facts, sections}","properties":{
                "song":{"type":"string","maxLength":128},"fixture_sha256":{"type":"string","maxLength":64},
                "facts":{"type":"array","maxItems":4096,"items":{"type":"object","additionalProperties":false,"required":["id","kind","metric"],"properties":{
                  "id":{"type":"string","maxLength":64},"kind":{"type":"string","maxLength":32},"metric":{"type":"string","maxLength":128},
                  "value":{"type":"number"},"median":{"type":"number"},"section":{"type":"string","maxLength":64},
                  "direction":{"type":"string","maxLength":32},"units":{"type":"string","maxLength":64},"explanation":{"type":"string","maxLength":1024},
                  "track":{"type":"string","maxLength":128,"description":"the track's name as text the critique is compared with; no track is looked up"},"first_bar":{"type":"integer","minimum":1,"maximum":100000},"last_bar":{"type":"integer","minimum":1,"maximum":100000}}}},
                "sections":{"type":"array","maxItems":512,"items":{"type":"object","additionalProperties":false,"required":["id","start_bar","end_bar"],"properties":{
                  "id":{"type":"string","maxLength":64},"name":{"type":"string","maxLength":128},"kind":{"type":"string","maxLength":64},
                  "label":{"type":"string","maxLength":128},"start_bar":{"type":"integer","minimum":0},"end_bar":{"type":"integer","minimum":0}}}}}},
              "sources":{"type":"boolean","description":"also return the fact, value and bars behind each label"},
              "tool_results":{"type":"array","maxItems":4096,"items":{"type":"string","minLength":1,"maxLength":128},"description":"recorded tool-result ids; also count the statements citing them"},
              "session_id":{"type":"string","minLength":1,"maxLength":128,"description":"workspace session (when facts are measured from a project)"},
              "project_id":{"type":"string","minLength":1,"maxLength":128,"description":"opened project whose score gives the facts"},
              "candidate_id":{"type":"string","minLength":1,"maxLength":128,"description":"candidate of that project instead of its current version"}}})J"),
            parse(R"J({"type":"object","required":["schema","outcome","counts","statements","matches","marked","facts_source","basis"],"properties":{
              "schema":{"type":"string"},"checker_version":{"type":"integer"},"outcome":{"type":"string","enum":["all_supported","unsupported_present"]},
              "counts":{"type":"object","required":["supported","contradicted","unsupported","not_checkable","total"],"properties":{
                "supported":{"type":"integer"},"contradicted":{"type":"integer"},"unsupported":{"type":"integer"},"not_checkable":{"type":"integer"},"total":{"type":"integer"}}},
              "statements":{"type":"array","items":{"type":"object"}},"matches":{"type":"array","items":{"type":"object"}},
              "marked":{"type":"string"},"sources":{"type":"object"},"citations":{"type":"object"},"facts_source":{"type":"string","enum":["file","song"]},"basis":{"type":"string"}}})J"),
            {"score.read"}, SideEffect::ReadOnly, critiqueSupport);
}

}  // namespace mg::mcp
