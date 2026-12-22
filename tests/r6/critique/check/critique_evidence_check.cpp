// MG-2705: what stands behind a critique check.
//   core.critique_evidence: source facts and bars per statement, citations of recorded results, audio production claims.
//   core.critique_rates: false accept, false reject and abstain on planted statements and on the MG-701 set, whose counts
//   must equal the committed MG-741 report.
//   mcp.critique_sources: the tool gives the same content as the core, only when asked; it is read-only and no role tool
//   offers the rates.
// Exit code 0 means every check passed. Qt-free, offline, no model.
// Usage: critique_evidence_check evidence|rates|mcp <repo root>
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "../splitter/critique_set.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/critique_evidence.h"
#include "midigenesis/orchestration/role_tools.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

orch::CritiqueFactSet plantedFacts() {
    orch::CritiqueFactSet set;
    set.facts = {{"F-M", "metric", "melody.range_usage", "", "", 0.62, 0.0},
                 {"F-L1", "located", "song.hook_recurrence", "VERSE_1", "", 0.42, 0.0},
                 {"F-L2", "located", "song.hook_recurrence", "CHORUS_1", "", 0.75, 0.0},
                 {"F-X", "located", "song.section_contrast", "BRIDGE", "", 0.30, 0.0}};
    set.sections = {{"S1", "VERSE_1", 1, 8}, {"S2", "CHORUS_1", 9, 16}};
    return set;
}

orch::CritiqueSource sourceOf(const std::string& text) {
    const auto facts = plantedFacts();
    const auto sources = orch::critiqueSources(orch::checkCritique(text, facts), facts);
    check(sources.size() == 1, "one statement in: " + text);
    return sources.empty() ? orch::CritiqueSource{} : sources.front();
}

void sourceCases() {
    const auto chorus = sourceOf("In main-01, the song.hook_recurrence figure of 0.75 is located in CHORUS_1.");
    check(chorus.label == "supported" && chorus.factId == "F-L2" && chorus.measured == 0.75, "the fact of the named section is the source");
    check(chorus.section == "CHORUS_1" && chorus.firstBar == 9 && chorus.lastBar == 16, "the source names the bars 9-16");
    check(chorus.text == "Fact F-L2: song.hook_recurrence measured 0.75, bars 9-16 (CHORUS_1).", "source sentence: " + chorus.text);

    // The measured place is shown, not the place the critique claimed.
    const auto wrongPlace = sourceOf("In main-01, the song.section_contrast figure of 0.30 is located in VERSE_1.");
    check(wrongPlace.label == "contradicted" && wrongPlace.section == "BRIDGE" && !wrongPlace.firstBar && !wrongPlace.lastBar,
          "a section without known bars names no bars, and the claimed section is not shown as measured");

    const auto whole = sourceOf("In main-01, melody.range_usage is 0.80.");
    check(whole.label == "contradicted" && whole.factId == "F-M" && whole.section.empty() && !whole.firstBar, "a song-wide fact names no bars");
    check(whole.text == "Fact F-M: melody.range_usage measured 0.62, whole song.", "whole song sentence: " + whole.text);

    const auto none = sourceOf("In main-01, harmony.chord_tone_ratio is 0.90.");
    check(none.label == "unsupported" && none.factId.empty() && !none.measured && !none.firstBar && none.note.empty(), "no fact: no value and no bars");
    const Json entry = orch::critiqueSourcesJson({none})["entries"].asArray().front();
    check(!entry.contains("measured") && !entry.contains("first_bar") && !entry.contains("fact_id"), "missing parts are left out of the JSON");
    check(orch::critiqueSources(orch::checkCritique("", plantedFacts()), plantedFacts()).empty(), "an empty critique has no sources");
}

void productionCases() {
    // The label stays the stricter MG-747 one; the source entry says why no fact can exist.
    const auto reverb = sourceOf("The reverb of main-01 is 0.40.");
    check(reverb.label == "unsupported" && reverb.reason == "unknown_metric", "a reverb number: " + reverb.label + "/" + reverb.reason);
    check(reverb.note == orch::kOutsideTheScore && reverb.text.find("audio production") != std::string::npos, "a reverb number is outside the score");
    const auto taste = sourceOf("The reverb feels too polite.");
    check(taste.label == "not_checkable" && taste.note == orch::kOutsideTheScore, "a reverb taste statement stays not checkable");
    check(orch::namesAudioProduction("A louder MIX, please") && orch::namesAudioProduction("the stereo width"), "production words are found");
    check(!orch::namesAudioProduction("The mixed meter delays nothing"), "a longer word is not a production word");
}

void citationCases() {
    const std::string text = "melody.range_usage is 0.62 as r1 shows. The hook repeats [result:r7]. The chorus feels lovely.";
    const auto checked = orch::checkCritique(text, plantedFacts());
    const auto c = orch::critiqueCitations(checked, {"r1", "r2"});
    check(c.recorded == 2 && c.cited == 1 && c.unknown == 1 && c.uncited == 1, "one cited, one unknown, one uncited statement");
    check(c.statements.size() == 3 && c.statements[0].cited == std::vector<std::string>{"r1"} && c.statements[1].unknown == std::vector<std::string>{"r7"},
          "each statement lists its ids");
    const auto cited = [](const std::string& statement, const std::string& id) {
        return orch::critiqueCitations(orch::checkCritique(statement, plantedFacts()), {id}).cited == 1;
    };
    check(!cited("melody.range_usage is 0.62 as r10 shows.", "r1"), "r1 is not cited by r10");
    check(!cited("melody.range_usage is 0.62 as call-r1 shows.", "r1"), "r1 is not cited by call-r1");
    check(cited("melody.range_usage is 0.62, see r1.", "r1"), "an id before the final full stop counts");
    check(cited("melody.range_usage is 0.62 [result:r1].", "r1"), "a marked id counts");
    const auto both = orch::critiqueCitations(orch::checkCritique("melody.range_usage is 0.62 [result:r1] [result:r9].", plantedFacts()), {"r1"});
    check(both.cited == 1 && both.unknown == 1 && both.uncited == 0, "a known and an unknown id in one statement");

    const auto ids = [](const char* json) { return orch::resultIdsFromJson(Json::parse(json).value()); };
    check(ids(R"(["r1", {"id": "toolu_01.a:b-c"}])").ok(), "ids and objects with an id are read");
    for (const char* bad : {R"({"id": "r1"})", R"(["r1", "r1"])", R"([""])", R"(["r 1"])", R"([7])", R"([{"name": "r1"}])"})
        check(!ids(bad).ok() && ids(bad).error().code == "critique.result_ids", std::string("refused: ") + bad);
    check(!orch::resultIdsFromJson(Json(JsonArray{Json(std::string(129, 'a'))})).ok(), "a 129 character id is refused");
}

void plantedRates() {
    const std::map<std::string, orch::CritiqueFactSet> songs{{"main-01", plantedFacts()}};
    // The right labels below are planted, two of them against what the checker says, so each error kind occurs once.
    const std::vector<orch::LabelledStatement> set{
        {"accepted", "main-01", "In main-01, melody.range_usage is 0.62.", "contradicted"},
        {"rejected", "main-01", "In main-01, melody.range_usage is 0.80.", "supported"},
        {"abstained", "main-01", "The chorus feels lovely.", "unsupported"},
        {"right", "main-01", "In main-01, melody.range_usage is 0.80.", "contradicted"},
        {"taste", "main-01", "The verse feels boring.", "not_checkable"},
    };
    const auto r = orch::critiqueErrorRates(set, songs);
    check(r.ok(), "planted rates");
    if (!r.ok()) return;
    const auto& v = r.value();
    check(v.falseAccept.count == 1 && v.falseAccept.total == 3 && v.falseAccept.ids == std::vector<std::string>{"accepted"}, "false accept 1 of 3");
    check(v.falseReject.count == 1 && v.falseReject.total == 1 && v.falseReject.ids == std::vector<std::string>{"rejected"}, "false reject 1 of 1");
    check(v.abstain.count == 1 && v.abstain.total == 4 && v.abstain.ids == std::vector<std::string>{"abstained"}, "abstain 1 of 4");
    check(v.falseReject.rate() == 1.0, "the rate is count by total");

    const auto noWrong = orch::critiqueErrorRates({set[1]}, songs);
    check(noWrong.ok() && !noWrong.value().falseAccept.rate(), "no wrong statement: no false accept rate");
    if (noWrong.ok()) check(orch::critiqueErrorRatesJson(noWrong.value())["false_accept"]["rate"].isNull(), "an unavailable rate is null, not 0");

    check(!orch::critiqueErrorRates({{"x", "other", "Text.", "supported"}}, songs).ok(), "a song without facts is refused");
    check(orch::overallLabel(orch::checkCritique("melody.range_usage is 0.62. melody.range_usage is 0.80.", plantedFacts())) == "contradicted",
          "a text with several statements takes the most serious label");
    const std::string good = R"({"id": "a", "song": "s", "text": "T.", "label": "supported", "class": "ignored"})";
    check(orch::labelledStatementsFromJsonl(good + "\r\n\n").ok(), "a labelled line is read");
    const std::map<std::string, std::string> refused{{good + "\n" + good, "line 2"},
                                                     {good + "\n{", "line 2"},
                                                     {R"({"id": "a", "song": "s", "text": "T.", "label": "maybe"})", "line 1"},
                                                     {R"({"id": "a", "text": "T.", "label": "supported"})", "line 1"},
                                                     {"", "no labelled statement"}};
    for (const auto& [text, where] : refused) {
        const auto bad = orch::labelledStatementsFromJsonl(text);
        check(!bad.ok() && bad.error().message.find(where) != std::string::npos, "refused with its place: " + text);
    }
}

// The 600 frozen statements: the error counts follow from the label table of the committed MG-741 report.
void frozenSetRates(const std::filesystem::path& root) {
    const auto files = critique_test::readSetFiles(root);
    critique_test::CritiqueSet set;
    const std::string problem = critique_test::loadCritiqueSet(files, set);
    check(problem.empty(), "the frozen set loads: " + problem);
    const auto reportText = critique_test::readBytes(root / "tests/r6/critique/matcher/validation-report.json");
    const auto report = Json::parse(reportText.value_or(""));
    check(report.ok(), "the committed report loads");
    if (!problem.empty() || !report.ok()) return;
    const auto labelled = orch::labelledStatementsFromJsonl(files.at("tests/r6/critique/validation_set/statements.jsonl"));
    check(labelled.ok(), "the frozen statements are labelled statements");
    if (!labelled.ok()) return;
    std::map<std::string, orch::CritiqueFactSet> songs;
    for (const Json& song : set.facts["songs"].asArray()) songs[song["song"].asString()] = orch::critiqueFactSetFromJson(song);
    const auto rates = orch::critiqueErrorRates(labelled.value(), songs);
    check(rates.ok(), "the rates of the frozen set");
    if (!rates.ok()) return;
    const Json j = orch::critiqueErrorRatesJson(rates.value());
    const Json& table = report.value()["confusion"];
    check(j["labels"].dump() == table.dump(), "the label table equals the committed report: " + j["labels"].dump());
    check(j["statements"].asInt() == 600, "600 statements");
    check(j["false_accept"]["count"].asInt() == 0 && j["false_accept"]["total"].asInt() == 200, "0 of 200 falsely accepted");
    check(j["false_reject"]["count"].asInt() == 0 && j["false_reject"]["total"].asInt() == 200, "0 of 200 falsely rejected");
    check(j["abstain"]["count"].asInt() == 0 && j["abstain"]["total"].asInt() == 400, "0 of 400 abstained");
}

Json call(mcp::McpServer& server, Json arguments) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json("evaluate.critique_support");
    params["arguments"] = std::move(arguments);
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(1);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    const auto reply = server.handle(msg);
    return reply ? (*reply)["result"] : Json();
}

void toolCases() {
    const auto facts = plantedFacts();
    const std::string text = "melody.range_usage is 0.62 as r1 shows. The hook repeats [result:r7]. The reverb of main-01 is 0.40.";
    const auto checked = orch::checkCritique(text, facts);
    mcp::McpServer server(mcp::builtinRegistry());
    Json args = Json::object();
    args["critique"] = Json(text);
    args["facts"] = Json::object();
    args["facts"]["facts"] = orch::critiqueFactSetJson(facts)["facts"];
    args["facts"]["sections"] = orch::critiqueFactSetJson(facts)["sections"];
    const Json plain = call(server, args);
    check(!plain["isError"].asBool(false) && !plain["structuredContent"].contains("sources") && !plain["structuredContent"].contains("citations"),
          "neither view without asking");
    args["sources"] = Json(true);
    args["tool_results"] = Json(JsonArray{Json("r1")});
    const Json asked = call(server, args);
    const Json& got = asked["structuredContent"];
    check(got["sources"].dump() == orch::critiqueSourcesJson(orch::critiqueSources(checked, facts)).dump(), "the tool gives the core's sources");
    check(got["citations"].dump() == orch::critiqueCitationsJson(orch::critiqueCitations(checked, {"r1"})).dump(), "the tool gives the core's citations");
    for (const char* k : {"outcome", "counts", "statements", "matches", "marked", "schema", "facts_source", "basis"})
        check(got[k].dump() == plain["structuredContent"][k].dump(), std::string("unchanged by the new views: ") + k);
    args["tool_results"] = Json(JsonArray{Json("r1"), Json("r1")});
    const Json refused = call(server, args);
    check(refused["isError"].asBool(false) && refused.dump().find("mcp.critique.bad_tool_results") != std::string::npos, "a repeated id is refused");

    // AI roles reach the check only as a read-only tool, and nothing that measures or labels the checker.
    const mcp::ToolRegistry registry = mcp::builtinRegistry();
    const mcp::ToolSpec* spec = registry.find("evaluate.critique_support");
    check(spec && spec->sideEffect == mcp::SideEffect::ReadOnly, "the tool is read-only");
    for (const auto& set : orch::roleToolSets())
        for (const std::string& name : orch::roleToolNames(set.role))
            check(name.find("rates") == std::string::npos && name.find("labelled") == std::string::npos, set.role + " is offered " + name);
    if (spec) check(spec->inputSchema.dump().find("labelled") == std::string::npos, "the tool takes no labelled set");
}

}  // namespace

MG_TEST_MAIN_ARGS(critique_evidence_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: critique_evidence_check evidence|rates|mcp <repo root>\n");
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "evidence") {
        sourceCases();
        productionCases();
        citationCases();
    } else if (mode == "rates") {
        plantedRates();
        frozenSetRates(argv[2]);
    } else if (mode == "mcp") {
        toolCases();
    } else {
        return 2;
    }
    std::printf("critique_evidence_check %s: %s\n", mode.c_str(), failures == 0 ? "OK" : "FAILED");
    return failures == 0 ? 0 : 1;
}
