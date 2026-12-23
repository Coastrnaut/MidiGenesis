// MG-3591 (FR-006, SC-004): every MCP tool with a track (lane) field accepts "id:<n>". Qt-free; links mg_mcp.
//   registry  every string field named track or part in any tool's input schema says it takes "id:<n>"; the list of
//             such tools is printed, and the tools of the feature must be in it. One field is left out by its place, not
//             its tool: evaluate.critique_support facts.facts[].track is compared text (MG-3591 amendment 002).
//   calls     two score tracks named BASS: a plan tool given the id of one of them refuses (lane.ambiguous) rather than
//             changing the other; a unique track's id acts like its name; an unknown id is lane.unknown.
//   export    export.midi returns the channel plan and one file per used port.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <set>
#include <string>

#include "mcp_workspace_fixture.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using mg::Json;
using mgtest::args;

namespace {

const char* kTrio = R"(MGL 1
COMPOSITION "Trio study"
TEMPO 100
KEY A_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | iv | V | i }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER A1..A2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int registryScan() {
    const auto registry = mg::mcp::builtinRegistry();
    std::set<std::string> withTrack;
    int missing = 0, comparedText = 0;
    std::function<void(const std::string&, const std::string&, const Json&)> walk = [&](const std::string& tool, const std::string& at,
                                                                                         const Json& schema) {
        if (schema.isObject()) {
            const Json& props = schema["properties"];
            if (props.isObject())
                for (const char* field : {"track", "part"}) {
                    const Json& f = props[field];
                    if (!f.isObject() || f["type"].asString() != "string") continue;  // integer track indexes are positions
                    if (tool + " " + at + field == "evaluate.critique_support facts.facts[].track") {
                        if (contains(f["description"].asString(), "no track is looked up")) ++comparedText;
                        continue;
                    }
                    withTrack.insert(tool);
                    if (!contains(f["description"].asString(), "id:<n>")) {
                        std::fprintf(stderr, "%s: field '%s' does not take id:<n>\n", tool.c_str(), field);
                        ++missing;
                    }
                }
            for (const auto& [key, value] : schema.asObject()) {
                if (key == "properties" && value.isObject())
                    for (const auto& [name, field] : value.asObject()) walk(tool, at + name + (field["type"].asString() == "array" ? "[]." : "."), field);
                else
                    walk(tool, at, value);
            }
        } else if (schema.isArray()) {
            for (const auto& value : schema.asArray()) walk(tool, at, value);
        }
    };
    for (const auto* spec : registry.tools()) walk(spec->name, "", spec->inputSchema);
    CHECK(missing == 0);
    CHECK(comparedText == 1);  // the one field left out is there and says so
    for (const char* t : {"arrangement.apply", "generator.apply", "rhythm.apply", "evaluate.metrics", "score.notes", "evolve.search", "export.lanes"})
        CHECK(withTrack.count(t) == 1);
    std::string list;
    for (const auto& t : withTrack) list += (list.empty() ? "" : ",") + t;
    std::printf("lane_id_fields_check: %zu tools with a track field, all take id:<n>: %s\n", withTrack.size(), list.c_str());
    return 0;
}

int planToolCalls() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto& proj = f.ws()->session(o.session)->open.at(o.project);
    mg::StableId drumsId = 0, bassId = 0, leadId = 0;
    for (auto& t : proj.project.score.tracks) {
        if (t.name == "DRUMS") drumsId = t.id;
        if (t.name == "BASS") bassId = t.id;
        if (t.name == "LEAD") { t.name = "BASS"; leadId = t.id; }  // two score tracks named BASS
    }
    CHECK(drumsId != 0 && bassId != 0 && leadId != 0);
    proj.revision = mg::mgl::revisionOf(proj.project);
    const Json on = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(proj.revision)}});
    auto arrange = [&](const std::string& track) {
        Json a = on;
        a["changes"] = Json(mg::JsonArray{args({{"track", Json(track)}, {"mute", Json(true)}})});
        return f.call("arrangement.apply", a);
    };
    // the id of a track whose name another track shares: refused, the other track is never changed
    auto shared = arrange("id:" + std::to_string(leadId));
    CHECK(shared.isError && contains(shared.text, "lane.ambiguous") && contains(shared.text, "(id " + std::to_string(leadId) + ")"));
    // a unique track's id acts like its name
    auto byId = arrange("id:" + std::to_string(drumsId));
    CHECK(!byId.isError);
    CHECK(byId.structured["scope"]["changed"].size() == 1);
    CHECK(contains(byId.structured["scope"]["changed"].dump(), "DRUMS"));
    // an id no track holds
    auto unknown = arrange("id:99999");
    CHECK(unknown.isError && contains(unknown.text, "lane.unknown"));
    Json gen = on;
    gen["track"] = Json("id:99999");
    gen["strategy"] = Json("bass_walking");
    gen["seed"] = Json(3);
    gen["section"] = Json("A");
    auto g = f.call("generator.apply", gen);
    CHECK(g.isError && contains(g.text, "lane.unknown"));
    gen["track"] = Json("id:" + std::to_string(bassId));
    auto gShared = f.call("generator.apply", gen);
    CHECK(gShared.isError && contains(gShared.text, "lane.ambiguous"));
    Json rh = on;
    rh["track"] = Json("id:99999");
    rh["strategy"] = Json("drums_rock");
    rh["seed"] = Json(3);
    rh["section"] = Json("A");
    auto r = f.call("rhythm.apply", rh);
    CHECK(r.isError && contains(r.text, "lane.unknown"));
    std::printf("lane_id_fields_check: plan tools refuse shared and unknown ids, take a unique id\n");
    return 0;
}

int exportMidiPlan() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    f.setExportAllowed(true);
    const auto o = f.open("trio.mgl");
    const Json on = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    auto one = f.call("export.midi", on);
    CHECK(!one.isError);
    CHECK(one.structured["channel_plan"]["schema"].asString() == "mg.planned_export");
    CHECK(one.structured["channel_plan"]["ports_used"].asInt() == 1 && !one.structured["channel_plan"]["source_routes_kept"].asBool(true));
    CHECK(one.structured["files"].asArray().size() == 1);
    CHECK(one.structured["files"].asArray()[0]["sha256"].asString() == one.structured["sha256"].asString());
    CHECK(one.structured["channel_plan"]["routes"].asArray().size() == static_cast<std::size_t>(one.structured["tracks"].asInt()));
    Json two = on;
    two["ports"] = Json(2);
    auto wide = f.call("export.midi", two);
    CHECK(!wide.isError && wide.structured["sha256"].asString() == one.structured["sha256"].asString());
    CHECK(wide.structured["channel_plan"]["ports_allowed"].asInt() == 2 && wide.structured["files"].asArray().size() == 1);
    std::printf("lane_id_fields_check: export.midi returns the channel plan and its files\n");
    return 0;
}

// Lead review M1: an id on the export.lanes part reaches the part it names even when another part's name is that part's
// number. DRUMS is renamed "3" and LEAD is the song's third part: "id:<LEAD>" must put LEAD on the lane, not the part "3".
int exportLanesIdIsNotAName() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    f.setExportAllowed(true);
    const auto o = f.open("trio.mgl");
    auto& proj = f.ws()->session(o.session)->open.at(o.project);
    mg::StableId leadId = 0;
    std::size_t leadIndex = 0;
    for (std::size_t i = 0; i < proj.project.score.tracks.size(); ++i) {
        auto& t = proj.project.score.tracks[i];
        if (t.name == "DRUMS") t.name = "3";
        if (t.name == "LEAD") { leadId = t.id; leadIndex = i; }
    }
    CHECK(leadId != 0 && leadIndex == 2);
    proj.revision = mg::mgl::revisionOf(proj.project);
    const int lane = 12;
    Json on = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"layout", Json("general-14")}});
    on["assign"] = Json(mg::JsonArray{args({{"part", Json("id:" + std::to_string(leadId))}, {"lane", Json(lane)}})});
    auto r = f.call("export.lanes", on);
    CHECK(!r.isError);
    bool leadAssigned = false, numberNameAssigned = false;
    for (const auto& part : r.structured["lane_report"]["parts"].asArray()) {
        const bool assigned = part["reason"].asString() == "assigned";
        if (part["name"].asString() == "LEAD") leadAssigned = assigned && part["lanes"].asArray().at(0)["lane"].asInt() == lane;
        if (part["name"].asString() == "3") numberNameAssigned = assigned;
    }
    CHECK(leadAssigned);
    CHECK(!numberNameAssigned);
    // the bare text "3" keeps its MG-3540 meaning: the part named "3" (by name first)
    on["assign"] = Json(mg::JsonArray{args({{"part", Json("3")}, {"lane", Json(lane)}})});
    auto byName = f.call("export.lanes", on);
    CHECK(!byName.isError);
    for (const auto& part : byName.structured["lane_report"]["parts"].asArray())
        if (part["name"].asString() == "3") CHECK(part["reason"].asString() == "assigned");
    std::printf("lane_id_fields_check: export.lanes id:<n> is never read as a part's name\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(lane_id_fields_check) {
    if (registryScan() != 0) return 1;
    if (planToolCalls() != 0) return 1;
    if (exportMidiPlan() != 0) return 1;
    if (exportLanesIdIsNotAName() != 0) return 1;
    std::printf("lane_id_fields_check: OK\n");
    return 0;
}
