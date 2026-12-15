#include "mg_test_main.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/mcp/tool_registry.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#define EXPECT_ANALYSIS(x) do { if (!(x)) { std::fprintf(stderr, "chart analysis failed line %d: %s\n", __LINE__, #x); return 1; } } while (false)

MG_TEST_MAIN_ARGS(chart_analysis_check, int argc, char** argv) {
    using namespace mg;
    using namespace mg::chart;
    EXPECT_ANALYSIS(argc == 2);
    const Json options = JsonObject{{"weights", "rock"}, {"loop_bars", 3}};
    EXPECT_ANALYSIS(!analyzeChart("", Dialect::Funk, options).ok());
    // Interval probes only. A low step count is insufficient evidence of a triad.
    const auto observe = [](std::initializer_list<int> pitches) {
        std::vector<Note> line;
        for (int pitch : pitches) {
            Note n;
            n.pitch = pitch;
            line.push_back(n);
        }
        return leadObservation(line);
    };
    EXPECT_ANALYSIS(observe({})["stepwise_share"].asString() == "unknown");
    EXPECT_ANALYSIS(observe({60, 60, 60, 60})["possible_arpeggio_only"].asString() == "unknown");
    EXPECT_ANALYSIS(observe({60, 60, 62, 66})["stepwise_share"].asDouble() == 0.5);
    EXPECT_ANALYSIS(observe({60, 64, 67, 60})["possible_arpeggio_only"].asBool());
    EXPECT_ANALYSIS(!observe({60, 65, 70, 60})["possible_arpeggio_only"].asBool());
    const auto registry = mcp::builtinRegistry();
    const auto* spec = registry.find("chart.analyze");
    EXPECT_ANALYSIS(spec && spec->sideEffect == mcp::SideEffect::ReadOnly);
    for (const auto d : {Dialect::Industrial, Dialect::Funk}) {
        const std::string name = d == Dialect::Industrial ? "industrial-035" : "funk-002";
        std::ifstream f(std::string(argv[1]) + "/" + name + ".mgchart", std::ios::binary);
        const std::string text(std::istreambuf_iterator<char>{f}, {});
        EXPECT_ANALYSIS(!text.empty());
        EXPECT_ANALYSIS(!analyzeChart(text, d, Json::object()).ok());
        EXPECT_ANALYSIS(!analyzeChart(text, d, JsonObject{{"weights", "rock"}, {"loop_bars", -1}}).ok());
        if (d == Dialect::Funk) {
            // Isolate the first existing kit placement. No pitched evidence remains.
            const auto section = text.find("SECTION ");
            const auto kit = text.find("3 kitI", section);
            EXPECT_ANALYSIS(section != std::string::npos && kit != std::string::npos);
            auto drums = text.substr(0, text.find('\n', section) + 1) + text.substr(kit, text.find('\n', kit) - kit) + "\nEND OF SONG\n";
            auto sparse = analyzeChart(drums, d, options);
            EXPECT_ANALYSIS(sparse.ok() && sparse.value()["key_estimate"]["status"].asString() == "unknown");
            EXPECT_ANALYSIS(sparse.value()["metrics"]["melody.stepwise_ratio"].asString() == "unknown");
            EXPECT_ANALYSIS(sparse.value()["metrics"]["harmony.scale_alignment"].asString() == "unknown");
            const auto bass = text.find("4 bassPick", section);
            EXPECT_ANALYSIS(bass != std::string::npos);
            auto isolated = text.substr(0, text.find('\n', section) + 1) +
                            text.substr(bass, text.find('\n', bass) - bass) + "\nEND OF SONG\n";
            auto single = analyzeChart(isolated, d, options);
            EXPECT_ANALYSIS(single.ok());
            EXPECT_ANALYSIS(single.value()["metrics"]["arrangement.role_separation"].asString() == "unknown");
            EXPECT_ANALYSIS(single.value()["metrics"]["harmony.dissonance_rate"].asString() == "unknown");
        }
        EXPECT_ANALYSIS(!analyzeChart(text, d, JsonObject{{"weights", "unknown-profile"}}).ok());
        auto result = analyzeChart(text, d, options);
        EXPECT_ANALYSIS(result.ok());
        const Json& j = result.value();
        EXPECT_ANALYSIS(j["metrics"]["longform.energy_arc_fit"].asString() == "unknown");
        EXPECT_ANALYSIS(j["metrics"]["expression.dynamic_arc_fit"].asString() == "unknown");
        EXPECT_ANALYSIS(j["metrics"]["harmony.dissonance_rate"].isNumber());
        EXPECT_ANALYSIS(j["leads"].size() == 3);
        EXPECT_ANALYSIS(j["composite"]["name"].asString() == "C_W");
        EXPECT_ANALYSIS(j["loop_bars"]["value"].asInt() == 3);
        for (const auto& pat : j["patterns"].asArray()) {
            const auto bars = pat["bars"].asInt();
            EXPECT_ANALYSIS(bars > 0 && pat["loop_drift"].asBool() == (bars % 3 != 0 && 3 % bars != 0));
        }
        EXPECT_ANALYSIS(j["leads"].asArray()[2]["lane"].asString() == (d == Dialect::Funk ? "LEAD" : "LEAD2"));
        EXPECT_ANALYSIS(j["sections"].size() > 0 && j["patterns"].size() > 0);
        EXPECT_ANALYSIS(j["metrics"]["harmony.chord_tone_ratio"].asString() == "unknown");
        EXPECT_ANALYSIS(j["likeness"]["maximum_reference_overlap"].asString() == "unknown");
        EXPECT_ANALYSIS(j["composite"]["weights"].asString() == "rock");
        Json args = JsonObject{{"source", text}, {"dialect", dialectName(d)}, {"weights", "rock"}, {"loop_bars", 3}};
        mcp::ToolContext ctx;
        auto response = registry.call("chart.analyze", args, ctx);
        EXPECT_ANALYSIS(response && !response->isError && response->structured.dump() == j.dump());
        Json ref = JsonObject{{"id", name}, {"dialect", dialectName(d)}, {"source", text}, {"provenance", "unknown"}};
        args["references"] = JsonArray{ref};
        EXPECT_ANALYSIS(!analyzeChart(text, d, args).ok());
        ref["provenance"] = "approved:project test fixture";
        args["references"] = JsonArray{ref};
        auto same = analyzeChart(text, d, args);
        EXPECT_ANALYSIS(same.ok() && same.value()["likeness"]["maximum_reference_overlap"].asDouble() == 1.0);
        EXPECT_ANALYSIS(analyzeChart(text, d, options).value().dump() == j.dump());
    }
    std::puts("chart_analysis_check: OK");
    return 0;
}
