// `studio critique check` (MG-747, R6-159). Contract:
// specs/747-mg-747-critique-check-studio-command-mcp-tool-and-comme/contracts/critique-check.md.
// Checks a critique (plain text, or JSON: a string, {text}, or [{text}] joined with one blank line) against measured
// facts: --facts FILE (the MG-701 per-song shape {facts, sections}, or a full MG-701 facts.json with --facts-song ID)
// or the opened song (studio --input / --project), whose facts are its registered metric values, its sections and the
// independent critic's findings (default options). The result is the mg_core guard serialised: statements, matches,
// counts, outcome (all_supported | unsupported_present, exit 0 either way) and the marked text. Read-only; never
// commits; no provider, network, clock or path in the result. MG-2705: --sources adds the fact and bars behind each label,
// --tool-results FILE counts the statements that cite a recorded result, and `studio critique rates` measures the checker on
// labelled statements. Qt-free.
#include <map>
#include <string>

#include "studio_core.h"

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/critique_evidence.h"
#include "midigenesis/orchestration/independent_critic.h"

namespace mg::studio {

namespace {

using R = Result<Json>;
constexpr std::size_t kMaxCritiqueBytes = 1024u * 1024u;
constexpr std::size_t kMaxFactsBytes = 64u * 1024u * 1024u;

R usage(const std::string& message) { return R::fail("studio.usage.critique_check", message); }

// The critique text: plain text, or JSON (string, {text}, [{text}] joined by a blank line).
Result<std::string> critiqueText(const std::string& raw) {
    std::size_t i = 0;
    while (i < raw.size() && (raw[i] == ' ' || raw[i] == '\t' || raw[i] == '\r' || raw[i] == '\n')) ++i;
    if (i == raw.size() || (raw[i] != '{' && raw[i] != '[' && raw[i] != '"')) return raw;
    auto j = Json::parse(raw);
    if (!j.ok()) return Result<std::string>::fail("studio.parse.critique", "the critique looks like JSON but does not parse: " + j.error().message);
    const Json& v = j.value();
    if (v.isString()) return v.asString();
    if (v.isObject() && v["text"].isString()) return v["text"].asString();
    if (v.isArray()) {
        std::string out;
        for (const auto& e : v.asArray()) {
            if (!e.isObject() || !e["text"].isString())
                return Result<std::string>::fail("studio.parse.critique", "a critique list holds objects with a string 'text'");
            if (!out.empty()) out += "\n\n";
            out += e["text"].asString();
        }
        return out;
    }
    return Result<std::string>::fail("studio.parse.critique", "a JSON critique is a string, an object with 'text' or a list of such objects");
}

Result<orch::CritiqueFactSet> factsFromFile(const std::string& path, const Json& songParam) {
    using RF = Result<orch::CritiqueFactSet>;
    auto text = readText(path, kMaxFactsBytes);
    if (!text.ok()) return RF::fail("studio.io.facts", "cannot read the facts file: " + text.error().message);
    auto j = Json::parse(text.value());
    if (!j.ok()) return RF::fail("studio.parse.facts", "the facts file is not valid JSON: " + j.error().message);
    Json song = j.value();
    if (song.isObject() && song["songs"].isArray()) {  // a full MG-701 facts.json: pick one song
        if (!songParam.isString())
            return RF::fail("studio.usage.critique_check", "the facts file holds several songs; name one with --facts-song");
        Json found;
        for (const auto& s : song["songs"].asArray())
            if (s["song"].isString() && s["song"].asString() == songParam.asString()) found = s;
        if (!found.isObject()) return RF::fail("studio.usage.critique_check", "no song '" + songParam.asString() + "' in the facts file");
        song = found;
    } else if (songParam.isString()) {
        return RF::fail("studio.usage.critique_check", "--facts-song applies to a facts file with several songs");
    }
    if (!song.isObject() || !song["facts"].isArray() || (song.contains("sections") && !song["sections"].isArray()))
        return RF::fail("studio.parse.facts", "the facts file must be an object with a 'facts' list (and an optional 'sections' list)");
    for (const auto& f : song["facts"].asArray())
        if (!f.isObject() || !f["id"].isString() || !f["kind"].isString() || !f["metric"].isString())
            return RF::fail("studio.parse.facts", "every fact needs string 'id', 'kind' and 'metric'");
    if (!song.contains("sections")) song["sections"] = Json::array();
    return orch::critiqueFactSetFromJson(song);
}

// MG-2705: the recorded result ids, a JSON list.
Result<std::vector<std::string>> recordedResults(const std::string& path) {
    using RI = Result<std::vector<std::string>>;
    auto text = readText(path, kMaxCritiqueBytes);
    if (!text.ok()) return RI::fail("studio.io.tool_results", "cannot read the recorded results: " + text.error().message);
    auto list = Json::parse(text.value());
    if (!list.ok()) return RI::fail("studio.parse.tool_results", "the recorded results are not valid JSON: " + list.error().message);
    auto ids = orch::resultIdsFromJson(list.value());
    if (!ids.ok()) return RI::fail("studio.usage.critique_check", ids.error().message);
    return ids;
}

R cmdCritiqueCheck(Invocation& inv) {
    if (inv.params["args"].isArray() && inv.params["args"].size() > 0) return usage("critique check takes no positional words");
    const bool songGiven = !inv.inputPath.empty() || !inv.projectDir.empty();
    const bool factsGiven = inv.params["facts"].isString();
    if (factsGiven == songGiven)
        return usage(factsGiven ? "give one fact source: --facts FILE or a song (--input/--project), not both"
                                : "no fact source: give --facts FILE or a song with --input/--project");
    if (!inv.params["critique"].isString()) return usage("--critique FILE is required");
    auto raw = readText(inv.params["critique"].asString(), kMaxCritiqueBytes);
    if (!raw.ok() && raw.error().code == "io.too_large") return usage("the critique file is larger than 1 MiB");
    if (!raw.ok()) return R::fail("studio.io.critique", "cannot read the critique file: " + raw.error().message);
    auto text = critiqueText(raw.value());
    if (!text.ok()) return R(text.error());

    orch::CritiqueFactSet facts;
    if (factsGiven) {
        auto f = factsFromFile(inv.params["facts"].asString(), inv.params["facts_song"]);
        if (!f.ok()) return R(f.error());
        facts = std::move(f).take();
    } else {
        auto snap = inv.service.snapshot(inv.branch());
        if (!snap.ok()) return R(snap.error());
        orch::CriticInput input;
        input.score = snap->envelope.score;
        const orch::CriticReport report = orch::critique(input);  // the independent critic, offline, default options
        facts = orch::critiqueFactsFromScore(input.score, report);
    }
    const orch::CritiqueCheck check = orch::checkCritique(text.value(), facts);
    Json out = orch::critiqueCheckJson(check, text.value());
    out["facts_source"] = factsGiven ? "file" : "song";
    if (!factsGiven) out["facts"] = orch::critiqueFactSetJson(facts);
    out["basis"] = "support of statements by measured facts; not musical judgement";
    if (inv.params["sources"].asBool()) out["sources"] = orch::critiqueSourcesJson(orch::critiqueSources(check, facts));
    if (inv.params["tool_results"].isString()) {
        auto ids = recordedResults(inv.params["tool_results"].asString());
        if (!ids.ok()) return R(ids.error());
        out["citations"] = orch::critiqueCitationsJson(orch::critiqueCitations(check, ids.value()));
    }
    return out;
}

// MG-2705: the checker's errors on statements whose right label is known.
R cmdCritiqueRates(Invocation& inv) {
    const auto wrongUse = [](const std::string& message) { return R::fail("studio.usage.critique_rates", message); };
    if (inv.params["args"].isArray() && inv.params["args"].size() > 0) return wrongUse("critique rates takes no positional words");
    if (!inv.params["labelled"].isString() || !inv.params["facts"].isString()) return wrongUse("--labelled FILE and --facts FILE are required");
    auto labelled = readText(inv.params["labelled"].asString(), kMaxFactsBytes);
    if (!labelled.ok()) return R::fail("studio.io.labelled", "cannot read the labelled statements: " + labelled.error().message);
    auto set = orch::labelledStatementsFromJsonl(labelled.value());
    if (!set.ok()) return R::fail("studio.parse.labelled", set.error().message);
    auto text = readText(inv.params["facts"].asString(), kMaxFactsBytes);
    if (!text.ok()) return R::fail("studio.io.facts", "cannot read the facts file: " + text.error().message);
    auto facts = Json::parse(text.value());
    if (!facts.ok() || !facts.value()["songs"].isArray()) return R::fail("studio.parse.facts", "the facts file needs a 'songs' list");
    std::map<std::string, orch::CritiqueFactSet> songs;
    for (const Json& song : facts.value()["songs"].asArray()) {
        if (!song["song"].isString() || !song["facts"].isArray() || !song["sections"].isArray())
            return R::fail("studio.parse.facts", "every song needs a text 'song' and the lists 'facts' and 'sections'");
        songs[song["song"].asString()] = orch::critiqueFactSetFromJson(song);
    }
    auto rates = orch::critiqueErrorRates(set.value(), songs);
    if (!rates.ok()) return R::fail("studio.parse.labelled", rates.error().message);
    return orch::critiqueErrorRatesJson(rates.value());
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo checkCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"J({"type": "object", "additionalProperties": false, "properties": {
        "critique": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the critique file: plain text, or JSON (string, {text} or [{text}])"},
        "facts": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "facts file: MG-701 per-song shape {facts, sections} or a full facts.json with --facts-song"},
        "facts_song": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the song id inside a full MG-701 facts.json"},
        "sources": {"type": "boolean", "description": "add the measured fact, its value and its bars behind each label"},
        "tool_results": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a JSON list of recorded tool-result ids; adds the counts of cited, uncited and unknown statements"},
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "song mode: the branch whose head is measured, default main"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})J");
    c.output = schemaOf(R"J({"type": "object", "required": ["schema", "outcome", "counts", "statements", "matches", "marked", "facts_source", "basis"],
        "properties": {"schema": {"type": "string", "enum": ["mg.critique.check/1"]}, "checker_version": {"type": "integer", "minimum": 1},
        "outcome": {"type": "string", "enum": ["all_supported", "unsupported_present"]},
        "counts": {"type": "object", "required": ["supported", "contradicted", "unsupported", "not_checkable", "total"], "properties": {
            "supported": {"type": "integer", "minimum": 0}, "contradicted": {"type": "integer", "minimum": 0}, "unsupported": {"type": "integer", "minimum": 0},
            "not_checkable": {"type": "integer", "minimum": 0}, "total": {"type": "integer", "minimum": 0}}},
        "statements": {"type": "array", "items": {"type": "object"}}, "matches": {"type": "array", "items": {"type": "object"}},
        "marked": {"type": "string"}, "facts_source": {"type": "string", "enum": ["file", "song"]}, "facts": {"type": "object"},
        "sources": {"type": "object"}, "citations": {"type": "object"},
        "basis": {"type": "string"}}})J");
    c.outcomes = {"all_supported", "unsupported_present"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "critique", "check", "--critique", "{outdir}/critique.txt", "--input", "{song}", "--json"}, 3,
                   "a critique file that does not exist is studio.io.critique"},
                  {{"studio", "critique", "check", "--critique", "{outdir}/critique.txt", "--json"}, 2,
                   "no fact source (neither --facts nor a song) is studio.usage.critique_check"}};
    return c;
}

CatalogInfo ratesCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"J({"type": "object", "additionalProperties": false, "properties": {
        "labelled": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "one statement per line: {id, song, text, label}"},
        "facts": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the facts file with a songs list"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})J");
    c.output = schemaOf(R"J({"type": "object", "required": ["schema", "statements", "false_accept", "false_reject", "abstain", "labels", "basis"],
        "properties": {"schema": {"type": "string", "enum": ["mg.critique.rates/1"]}, "checker_version": {"type": "integer", "minimum": 1}, "statements": {"type": "integer", "minimum": 0},
        "false_accept": {"type": "object"}, "false_reject": {"type": "object"}, "abstain": {"type": "object"}, "labels": {"type": "object"},
        "basis": {"type": "string"}}})J");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "critique", "rates", "--labelled", "{outdir}/statements.jsonl", "--facts", "{outdir}/facts.json", "--json"}, 3,
                   "a labelled file that does not exist is studio.io.labelled"}};
    return c;
}

}  // namespace

void addCritiqueCheckCommand(Registry& r) {
    CommandRow row{"critique check",
                   "check a critique's statements against measured facts (--facts FILE or the song): supported, contradicted, unsupported or "
                   "not checkable, marked never removed; outcome all_supported | unsupported_present",
                   nullptr, false, {0, 1, 2, 3, 4, 5}, cmdCritiqueCheck};
    row.catalog = checkCatalog();
    row.songOptional = true;
    row.flags = {"sources"};
    r.add(std::move(row));

    CommandRow rates{"critique rates",
                     "how often the critique check is wrong on labelled statements (--labelled FILE, --facts FILE): false accept, false "
                     "reject and abstain, each as count, total, rate and statement ids; offline",
                     nullptr, false, {0, 1, 2, 3, 4}, cmdCritiqueRates};
    rates.catalog = ratesCatalog();
    rates.songOptional = true;
    r.add(std::move(rates));
}

}  // namespace mg::studio
