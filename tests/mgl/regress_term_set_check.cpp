// MG-3681 regress.term_set: the term set of a witness must equal the original's (chart headroom terms_equal_O).
// Planted from tests/fixtures/chart/funk-002.mgchart with chart.write: a BASS transposition keeps every term and passes;
// the SAX lead emptied in every section loses lead terms and fails. No verdicts are needed; dev fixture only.
#include "mg_test_main.h"
#include "midigenesis/analysis/chart_headroom.h"
#include "midigenesis/mgl/chart_writer.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#define EXPECT_TERMS(x) do { if (!(x)) { std::fprintf(stderr, "regress.term_set failed line %d: %s\n", __LINE__, #x); return 1; } } while (false)

namespace {
using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

// Every section of LANE rewritten: transposed by semis, or emptied.
std::string rewrite(std::string text, const std::string& lane, int semis, bool empty) {
    for (int section = 1; section <= 64; ++section) {
        auto take = mg::chart::extractChart(Json(JsonObject{{"dialect", "funk"}, {"source", text}, {"lane", lane}, {"section", section}}));
        if (!take.ok()) continue;
        Json request = take.value()["request"];
        if (!request["notes"].isArray() || !request["notes"].size()) continue;
        request["source"] = text;
        if (empty) {
            request["notes"] = Json::array();
            request["empty"] = true;
        } else {
            request["transpose"] = semis;
        }
        auto written = mg::chart::writeChart(request);
        if (!written.ok()) {
            std::fprintf(stderr, "regress.term_set: write %s section %d: %s %s\n", lane.c_str(), section,
                         written.error().code.c_str(), written.error().message.c_str());
            continue;
        }
        text = written.value()["source"].asString();
    }
    return text;
}

const Json* row(const Json& rows, const char* key, const std::string& value) {
    for (const auto& r : rows.asArray()) if (r[key].asString() == value) return &r;
    return nullptr;
}
}  // namespace

MG_TEST_MAIN_ARGS(regress_term_set_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("regress.term_set: FAIL usage: regress_term_set_check <fixture-dir>\n");
        return 1;
    }
    std::ifstream f(std::filesystem::path(argv[1]) / "funk-002.mgchart", std::ios::binary);
    const std::string o(std::istreambuf_iterator<char>{f}, {});
    EXPECT_TERMS(!o.empty());
    const std::string same = rewrite(o, "BASS", -12, false);
    const std::string lost = rewrite(o, "SAX", 0, true);
    EXPECT_TERMS(same != o && lost != o);
    Json input = JsonObject{{"original", o}, {"current", o}, {"dialect", "funk"}, {"weights", "funk"}, {"lead_lane", "SAX"}};
    input["witnesses"] = JsonArray{Json(JsonObject{{"id", "same"}, {"source", same}}), Json(JsonObject{{"id", "lost"}, {"source", lost}})};
    auto report = mg::chart::headroomReport(input);
    if (!report.ok()) {
        std::fprintf(stderr, "regress.term_set: report refused %s %s\n", report.error().code.c_str(), report.error().message.c_str());
        return 1;
    }
    const Json& ws = report.value()["witnesses"];
    const auto guardOf = [&](const char* id) -> const Json* {
        const Json* w = row(ws, "id", id);
        return w ? row((*w)["guards"], "guard", "terms_equal_O") : nullptr;
    };
    const Json* g1 = guardOf("same");
    const Json* g2 = guardOf("lost");
    EXPECT_TERMS(g1 && g2);
    std::printf("regress.term_set: same %s, lost %s %s\n", (*g1)["status"].asString().c_str(), (*g2)["status"].asString().c_str(),
                (*g2)["numbers"].dump().c_str());
    EXPECT_TERMS((*g1)["status"].asString() == "pass");
    EXPECT_TERMS((*g2)["status"].asString() == "fail");
    const Json& n = (*g2)["numbers"];
    EXPECT_TERMS(n["missing_terms"].size() > 0 || n["lead"].dump() != n["o_lead"].dump());
    std::puts("regress.term_set: OK");
    return 0;
}
